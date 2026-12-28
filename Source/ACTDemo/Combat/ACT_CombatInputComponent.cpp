#include "Combat/ACT_CombatInputComponent.h"
#include "Combat/ACT_GameplayTags.h"
#include "Combat/ACT_CombatStateComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "Combat/ACT_AttackComponent.h"
#include "Engine/World.h"

UACT_CombatInputComponent::UACT_CombatInputComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UACT_CombatInputComponent::PressAttack(FGameplayTag Ability, FGameplayTag Input)
{
    if (!Ability.IsValid() || !Input.IsValid())
    {
        return;
    }
    PendingAbility = Ability;
    AttackInput = Input;
    bDodgeHeld = false;
    ExpiresAt = GetWorld()->GetTimeSeconds() + AttackBufferSeconds;
    Flush();
}

void UACT_CombatInputComponent::PressDodge(FGameplayTag Ability)
{
    PendingAbility = Ability;
    AttackInput = FGameplayTag();
    bDodgeHeld = true;
    ExpiresAt = GetWorld()->GetTimeSeconds() + DodgeBufferSeconds;
    Flush();
}

void UACT_CombatInputComponent::SetDefenseHeld(bool bHeld)
{
    if (bHeld == bDefenseHeld)
    {
        return;
    }
    bPerfectBlockArmed = bHeld;
    if (bHeld)
    {
        DefensePressedAt = GetWorld()->GetTimeSeconds();
    }
    bDefenseHeld = bHeld;
    if (bHeld)
    {
        Flush();
    }
}

bool UACT_CombatInputComponent::IsPerfectBlockReady(float Window) const
{
    if (!bDefenseHeld || !bPerfectBlockArmed || Window <= 0.0f)
    {
        return false;
    }
    const double Elapsed = GetWorld()->GetTimeSeconds() - DefensePressedAt;
    return Elapsed >= 0.0 && Elapsed <= Window;
}

void UACT_CombatInputComponent::ClearPendingPress()
{
    PendingAbility = FGameplayTag();
    AttackInput = FGameplayTag();
    bDodgeHeld = false;
}

void UACT_CombatInputComponent::ResetInput()
{
    ClearPendingPress();
    bDefenseHeld = false;
    ConsumePerfectBlock();
}

bool UACT_CombatInputComponent::Flush(bool bDodgeOnly)
{
    AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(GetOwner());
    if (!Avatar || bDispatching)
    {
        return false;
    }

    TGuardValue<bool> DispatchGuard(bDispatching, true);
    const UACT_CombatStateComponent* Rules = Avatar->GetCombatState();
    if (!bDodgeHeld && GetWorld()->GetTimeSeconds() > ExpiresAt)
    {
        PendingAbility = FGameplayTag();
    }

    if (Rules->IsLocked())
    {
        return false;
    }
    if (PendingAbility.IsValid() && (!bDodgeOnly || !AttackInput.IsValid()))
    {
        const bool bAttack = AttackInput.IsValid();
        const UACT_AttackComponent* Combo = Avatar->GetAttackComponent();
        // An open combo input window may accept a press before the actual section jump.
        const bool bReady = bAttack && Combo && Combo->IsComboActive()
            ? Combo->IsInputWindowOpen()
            : Rules->Allows(bAttack ? EACT_Action::Attack : EACT_Action::Dodge);
        if (bReady)
        {
            const bool bAccepted = bAttack
                ? Avatar->GetAttackComponent()->RequestLightAttack(PendingAbility, AttackInput)
                : Avatar->TryActivateAbilityByTag(PendingAbility);
            PendingAbility = FGameplayTag();
            bDodgeHeld = false;
            if (bAccepted)
            {
                return true;
            }
        }
    }

    if (!bDodgeOnly && bDefenseHeld && Rules->CanDefend())
    {
        return Avatar->TryActivateAbilityByTag(ACTTags::Ability_Defend);
    }
    return false;
}
