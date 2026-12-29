#include "AI/ACT_AICombatComponent.h"
#include "Combat/ACT_GameplayTags.h"
#include "Combat/ACT_AttackComponent.h"
#include "Engine/World.h"

bool UACT_AICombatComponent::IsAttacking() const
{
    const UACT_AttackComponent* Combo = GetOwner()->FindComponentByClass<UACT_AttackComponent>();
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

bool UACT_AICombatComponent::IsAttackReady() const
{
    return !bWaitingForAttackEnd && GetWorld()->GetTimeSeconds() >= NextAttackTime;
}

bool UACT_AICombatComponent::TryAttack(AActor* Target)
{
    UpdateCooldown();
    if (!IsInRange(Target) || IsAttacking() || !IsAttackReady())
    {
        return false;
    }

    const FVector Direction = (Target->GetActorLocation() - GetOwner()->GetActorLocation()).GetSafeNormal2D();
    if (FVector::DotProduct(GetOwner()->GetActorForwardVector(), Direction) < FMath::Cos(FMath::DegreesToRadians(AttackAngle)))
    {
        return false;
    }

    UACT_AttackComponent* Attack = GetOwner()->FindComponentByClass<UACT_AttackComponent>();
    if (!Attack || !Attack->RequestLightAttackInDirection(ACTTags::Ability_Attack_Combo, ACTTags::Input_Attack_Light, Direction) || !IsAttacking())
    {
        return false;
    }

    bWaitingForAttackEnd = true;
    return true;
}
