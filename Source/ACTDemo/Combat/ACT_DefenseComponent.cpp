#include "Combat/ACT_DefenseComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Weapon/ACT_EquipmentComponent.h"
#include "Weapon/ACT_Weapon.h"
#include "Weapon/ACT_WeaponData.h"

UACT_DefenseComponent::UACT_DefenseComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

UACT_WeaponData* UACT_DefenseComponent::GetGuardWeapon() const
{
    const UACT_EquipmentComponent* Equipment = GetOwner()->FindComponentByClass<UACT_EquipmentComponent>();
    UACT_WeaponData* Data = Equipment && IsValid(Equipment->GetEquippedWeapon()) ? Equipment->GetWeaponData() : nullptr;
    return IsValid(Data) && Data->bCanDefend ? Data : nullptr;
}

FACT_DefenseResult UACT_DefenseComponent::EvaluateDefense(const FACT_HitInfo& Hit) const
{
    FACT_DefenseResult Outcome;
    Outcome.FinalDamage = Hit.Damage;
    const AActor* Defender = GetOwner();
    const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
    const UACT_WeaponData* Data = GetGuardWeapon();
    if (!ASC || !Data || !IsValid(Hit.Attacker) || !ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.Blocking"))))
    {
        return Outcome;
    }

    const FVector Direction = (Hit.Attacker->GetActorLocation() - Defender->GetActorLocation()).GetSafeNormal2D();
    const double Dot = FVector::DotProduct(Defender->GetActorForwardVector().GetSafeNormal2D(), Direction);
    if (!Direction.IsNearlyZero() && Dot >= FMath::Cos(FMath::DegreesToRadians(Data->DefenseHalfAngle)))
    {
        Outcome.Result = EACT_DefenseResult::Blocked;
        Outcome.FinalDamage *= 1.0f - FMath::Clamp(Data->DamageReduction, 0.0f, 1.0f);
    }
    return Outcome;
}
