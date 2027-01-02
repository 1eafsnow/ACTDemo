#include "AI/ACT_AICombatComponent.h"
#include "Combat/ACT_GameplayTags.h"
#include "Combat/ACT_AttackComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "Engine/World.h"

bool UACT_AICombatComponent::IsAttacking() const
{
    const AACT_CharacterBase* Fighter = Cast<AACT_CharacterBase>(GetOwner());
    const UACT_AttackComponent* Combo = Fighter ? Fighter->GetAttackComponent() : nullptr;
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

    const AACT_CharacterBase* Fighter = Cast<AACT_CharacterBase>(GetOwner());
    UACT_AttackComponent* Attack = Fighter ? Fighter->GetAttackComponent() : nullptr;
    if (!Attack || !Attack->RequestLightAttackInDirection(ACTTags::Ability_Attack_Combo, ACTTags::Input_Attack_Light, Direction) || !IsAttacking())
    {
        return false;
    }

    bWaitingForAttackEnd = true;
    return true;
}
