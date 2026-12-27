#include "AI/ACT_AICombatComponent.h"
#include "Combat/ACT_AttackComponent.h"
#include "Combo/ACT_ComboComponent.h"
#include "Engine/World.h"

bool UACT_AICombatComponent::IsAttacking() const
{
    const UACT_ComboComponent* Combo = GetOwner()->FindComponentByClass<UACT_ComboComponent>();
    return Combo && Combo->IsComboActive();
}

bool UACT_AICombatComponent::IsInRange(const AActor* Target) const
{
    return IsValid(Target) && GetOwner()->GetDistanceTo(Target) <= AttackRange;
}

void UACT_AICombatComponent::UpdateCooldown()
{
    if (bWaitingForAttackEnd && !IsAttacking())
    {
        bWaitingForAttackEnd = false;
        NextAttackTime = GetWorld()->GetTimeSeconds() + FMath::FRandRange(AttackIntervalMin, FMath::Max(AttackIntervalMin, AttackIntervalMax));
    }
}

bool UACT_AICombatComponent::TryAttack(AActor* Target)
{
    UpdateCooldown();
    if (!IsInRange(Target) || IsAttacking() || GetWorld()->GetTimeSeconds() < NextAttackTime)
    {
        return false;
    }

    const FVector Direction = (Target->GetActorLocation() - GetOwner()->GetActorLocation()).GetSafeNormal2D();
    if (FVector::DotProduct(GetOwner()->GetActorForwardVector(), Direction) < FMath::Cos(FMath::DegreesToRadians(AttackAngle)))
    {
        return false;
    }

    UACT_AttackComponent* Attack = GetOwner()->FindComponentByClass<UACT_AttackComponent>();
    if (!Attack || !Attack->RequestLightAttackInDirection(FGameplayTag::RequestGameplayTag(TEXT("Ability.Attack.Combo")), FGameplayTag::RequestGameplayTag(TEXT("Input.Attack.Light")), Direction) || !IsAttacking())
    {
        return false;
    }

    bWaitingForAttackEnd = true;
    return true;
}
