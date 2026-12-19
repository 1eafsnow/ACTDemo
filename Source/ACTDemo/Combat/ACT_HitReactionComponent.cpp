#include "Combat/ACT_HitReactionComponent.h"
#include "Ability/ACT_AttributeSet.h"
#include "Ability/ACT_GameplayEffect_Damage.h"
#include "Weapon/ACT_Weapon.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "Debug/ACT_Debug.h"

UACT_HitReactionComponent::UACT_HitReactionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UACT_HitReactionComponent::ReceiveHit(const FACT_HitInfo& HitInfo)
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

    if (TargetASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.Invincible"))))
    {
        return false;
    }

    FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
    Context.AddSourceObject(HitInfo.Weapon);
    Context.AddHitResult(HitInfo.HitResult);
    FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(UACT_GameplayEffect_Damage::StaticClass(), 1.0f, Context);
    if (!Spec.IsValid())
    {
        return false;
    }

    Spec.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(TEXT("Data.Damage")), -HitInfo.Damage);
    const float PreviousHealth = TargetASC->GetNumericAttribute(UACT_AttributeSet::GetHealthAttribute());
    SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
    if (TargetASC->GetNumericAttribute(UACT_AttributeSet::GetHealthAttribute()) >= PreviousHealth)
    {
        return false;
    }

    OnHitReceived.Broadcast(HitInfo);
    FGameplayEventData EventData;
    EventData.EventTag = FGameplayTag::RequestGameplayTag(TEXT("Event.Hit.React"));
    EventData.Instigator = HitInfo.Attacker;
    EventData.Target = Target;
    EventData.OptionalObject = HitInfo.Weapon;
    EventData.EventMagnitude = HitInfo.Damage;
    EventData.ContextHandle = Context;
    UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Target, EventData.EventTag, EventData);
    return true;
}
