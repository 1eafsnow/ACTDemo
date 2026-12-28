#include "Combat/ACT_DamageComponent.h"
#include "Combat/ACT_GameplayTags.h"
#include "Combat/ACT_CombatStateComponent.h"
#include "Combat/ACT_CombatInputComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "Weapon/ACT_WeaponData.h"
#include "Weapon/ACT_EquipmentComponent.h"
#include "Ability/ACT_AttributeSet.h"
#include "Ability/ACT_GameplayEffect_Damage.h"
#include "Weapon/ACT_Weapon.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "Debug/ACT_Debug.h"

UACT_DamageComponent::UACT_DamageComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

UACT_WeaponData* UACT_DamageComponent::GetGuardWeapon() const
{
    const AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(GetOwner());
    const UACT_EquipmentComponent* Equipment = Avatar ? Avatar->GetEquipmentComponent() : GetOwner()->FindComponentByClass<UACT_EquipmentComponent>();
    UACT_WeaponData* Data = Equipment && IsValid(Equipment->GetEquippedWeapon()) ? Equipment->GetWeaponData() : nullptr;
    return IsValid(Data) && Data->bCanDefend ? Data : nullptr;
}

FACT_DefenseResult UACT_DamageComponent::EvaluateDefense(const FACT_HitInfo& Hit) const
{
    FACT_DefenseResult Outcome;
    Outcome.FinalDamage = Hit.Damage;
    const AActor* Defender = GetOwner();
    const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
    const UACT_WeaponData* Data = GetGuardWeapon();
    if (!ASC || !Data || !IsValid(Hit.Attacker) || !ASC->HasMatchingGameplayTag(ACTTags::State_Blocking))
    {
        return Outcome;
    }

    const FVector Direction = (Hit.Attacker->GetActorLocation() - Defender->GetActorLocation()).GetSafeNormal2D();
    const double Dot = FVector::DotProduct(Defender->GetActorForwardVector().GetSafeNormal2D(), Direction);
    if (!Direction.IsNearlyZero() && Dot >= FMath::Cos(FMath::DegreesToRadians(Data->DefenseHalfAngle)))
    {
        const AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(Defender);
        if (Avatar && Avatar->GetCombatInput()->IsPerfectBlockReady(Data->PerfectBlockWindow))
        {
            Outcome.Result = EACT_DefenseResult::PerfectBlock;
            Outcome.FinalDamage = 0.0f;
            return Outcome;
        }
        Outcome.Result = EACT_DefenseResult::Blocked;
        Outcome.FinalDamage *= 1.0f - FMath::Clamp(Data->DamageReduction, 0.0f, 1.0f);
    }
    return Outcome;
}

bool UACT_DamageComponent::ReceiveHit(const FACT_HitInfo& HitInfo)
{
    AActor* Target = GetOwner();
    if (!IsValid(Target) || !Target->HasAuthority() || !IsValid(HitInfo.Attacker) || Target == HitInfo.Attacker || HitInfo.Damage <= 0.0f)
    {
        return false;
    }

    UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
    UAbilitySystemComponent* SourceASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitInfo.Attacker);
    if (!TargetASC || !SourceASC || !TargetASC->HasAttributeSetForAttribute(UACT_AttributeSet::GetHealthAttribute()) || TargetASC->GetNumericAttribute(UACT_AttributeSet::GetHealthAttribute()) <= 0.0f)
    {
        return false;
    }

    const AACT_CharacterBase* Character = Cast<AACT_CharacterBase>(Target);
    if (Character ? !Character->GetCombatState()->CanReceiveHit() : TargetASC->HasMatchingGameplayTag(ACTTags::State_Invincible))
    {
        return false;
    }

    FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
    Context.AddSourceObject(HitInfo.Weapon);
    Context.AddHitResult(HitInfo.HitResult);
    const FACT_DefenseResult Outcome = EvaluateDefense(HitInfo);
    const bool bPerfect = Outcome.Result == EACT_DefenseResult::PerfectBlock;
    const bool bBlocked = Outcome.Result == EACT_DefenseResult::Blocked;
    if (bPerfect && Character)
    {
        // Consume before broadcasting anything that can re-enter ReceiveHit.
        Character->GetCombatInput()->ConsumePerfectBlock();
        const UACT_WeaponData* Guard = GetGuardWeapon();
        AACT_CharacterBase* Attacker = Cast<AACT_CharacterBase>(HitInfo.Attacker.Get());
        if (Guard && Attacker && !SourceASC->HasMatchingGameplayTag(ACTTags::State_Dead))
        {
            const FVector Away = (Attacker->GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D();
            const float Duration = FMath::Max(0.05f, Guard->ParryStaggerDuration);
            Attacker->GetCombatState()->BeginStagger(Away * FMath::Max(0.0f, Guard->ParryPushDistance),
                Guard->ParryPushDuration, Duration);

            FGameplayEventData Recoil;
            Recoil.EventTag = ACTTags::Event_Parried;
            Recoil.Instigator = Target;
            Recoil.Target = Attacker;
            Recoil.EventMagnitude = Duration;
            UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Attacker, Recoil.EventTag, Recoil);
        }
    }
    const float Health = TargetASC->GetNumericAttribute(UACT_AttributeSet::GetHealthAttribute());
    const float Damage = bInfiniteHealth ? FMath::Min(Outcome.FinalDamage, FMath::Max(0.0f, Health - 1.0f)) : Outcome.FinalDamage;
    if (Damage > 0.0f)
    {
        FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(UACT_GameplayEffect_Damage::StaticClass(), 1.0f, Context);
        if (!Spec.IsValid())
        {
            return false;
        }

        Spec.Data->SetSetByCallerMagnitude(ACTTags::Data_Damage, -Damage);
        SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
        if (TargetASC->GetNumericAttribute(UACT_AttributeSet::GetHealthAttribute()) >= Health)
        {
            return false;
        }
    }

    if (TargetASC->GetNumericAttribute(UACT_AttributeSet::GetHealthAttribute()) <= 0.0f && !TargetASC->HasMatchingGameplayTag(ACTTags::State_Dead))
    {
        TargetASC->AddLooseGameplayTag(ACTTags::State_Dead);
        if (AACT_CharacterBase* Victim = Cast<AACT_CharacterBase>(Target))
        {
            Victim->StopCombatForDeath();
        }
    }

    // Combat feedback reports post-guard damage, even at the training health floor.
    FACT_HitInfo AppliedHit = HitInfo;
    AppliedHit.Damage = Outcome.FinalDamage;
    OnHitReceived.Broadcast(AppliedHit);
    FGameplayEventData EventData;
    EventData.EventTag = bBlocked ? ACTTags::Event_Block_React : ACTTags::Event_Hit_React;
    if (bPerfect)
    {
        EventData.EventTag = ACTTags::Event_Block_Perfect;
    }
    if (TargetASC->HasMatchingGameplayTag(ACTTags::State_Dead))
    {
        EventData.EventTag = ACTTags::Event_Death;
    }
    EventData.Instigator = HitInfo.Attacker;
    EventData.Target = Target;
    EventData.OptionalObject = HitInfo.Weapon;
    EventData.EventMagnitude = Outcome.FinalDamage;
    EventData.ContextHandle = Context;
    UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Target, EventData.EventTag, EventData);
    return true;
}
