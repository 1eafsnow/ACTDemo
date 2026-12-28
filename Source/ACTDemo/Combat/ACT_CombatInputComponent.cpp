#include "Combat/ACT_CombatInputComponent.h"
#include "Combat/ACT_ActionTransitionComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "Combat/ACT_AttackComponent.h"
#include "Combo/ACT_ComboComponent.h"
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
    bDefenseHeld = bHeld;
    if (bHeld)
    {
        Flush();
    }
}

void UACT_CombatInputComponent::ResetInput()
{
    PendingAbility = FGameplayTag();
    AttackInput = FGameplayTag();
    bDodgeHeld = false;
    bDefenseHeld = false;
}

bool UACT_CombatInputComponent::Flush(bool bDodgeOnly)
{
    AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(GetOwner());
    if (!Avatar || bDispatching)
    {
        return false;
    }

    TGuardValue<bool> DispatchGuard(bDispatching, true);
    const UACT_ActionTransitionComponent* Rules = Avatar->GetActionTransition();
    if (!bDodgeHeld && GetWorld()->GetTimeSeconds() > ExpiresAt)
    {
        PendingAbility = FGameplayTag();
    }

    if (PendingAbility.IsValid() && (!bDodgeOnly || !AttackInput.IsValid()))
    {
        const bool bAttack = AttackInput.IsValid();
        const UACT_ComboComponent* Combo = Avatar->FindComponentByClass<UACT_ComboComponent>();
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

    if (!bDodgeOnly && bDefenseHeld && Rules->Allows(EACT_Action::Defend))
    {
        return Avatar->TryActivateAbilityByTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Defend")));
    }
    return false;
}
