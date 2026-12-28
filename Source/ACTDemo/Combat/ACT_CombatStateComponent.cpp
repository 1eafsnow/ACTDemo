#include "Combat/ACT_CombatStateComponent.h"
#include "Combat/ACT_GameplayTags.h"
#include "Character/ACT_CharacterBase.h"
#include "AbilitySystemComponent.h"

UACT_CombatStateComponent::UACT_CombatStateComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UACT_CombatStateComponent::BeginAction(EACT_Action Action)
{
    Source = Action;
    ExplicitMask = 0;
    OpenMask = 0;
    bRecovery = false;
}

void UACT_CombatStateComponent::EndAction(EACT_Action Action)
{
    if (Source == Action)
    {
        BeginAction(EACT_Action::None);
    }
}

void UACT_CombatStateComponent::OpenRecovery()
{
    bRecovery = true;
}

bool UACT_CombatStateComponent::ApplyWindow(FGameplayTag Event)
{
    struct FWindow
    {
        EACT_Action Target;
        FGameplayTag Open;
        FGameplayTag Close;
    };

    static const FWindow Windows[] =
    {
        { EACT_Action::Attack, ACTTags::Event_Cancel_Attack_Open,
          ACTTags::Event_Cancel_Attack_Close },
        { EACT_Action::Dodge, ACTTags::Event_Cancel_Dodge_Open,
          ACTTags::Event_Cancel_Dodge_Close },
        { EACT_Action::Defend, ACTTags::Event_Cancel_Defend_Open,
          ACTTags::Event_Cancel_Defend_Close },
        { EACT_Action::Move, ACTTags::Event_Cancel_Move_Open,
          ACTTags::Event_Cancel_Move_Close },
    };

    for (const FWindow& Window : Windows)
    {
        if (Event != Window.Open && Event != Window.Close)
        {
            continue;
        }

        const uint8 Bit = 1u << static_cast<uint8>(Window.Target);
        ExplicitMask |= Bit;
        if (Event == Window.Open)
        {
            OpenMask |= Bit;
        }
        else
        {
            OpenMask &= ~Bit;
        }
        return true;
    }
    return false;
}

bool UACT_CombatStateComponent::Allows(EACT_Action Target) const
{
    if (IsLocked())
    {
        return false;
    }
    if (Source == EACT_Action::None)
    {
        return true;
    }
    if (Source == EACT_Action::Dodge && Target == EACT_Action::Dodge)
    {
        return false;
    }

    // A channel with an explicit notify keeps its own timing across legacy recovery.
    const uint8 Bit = 1u << static_cast<uint8>(Target);
    return (ExplicitMask & Bit) ? (OpenMask & Bit) != 0 : bRecovery;
}

bool UACT_CombatStateComponent::IsLocked() const
{
    const AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(GetOwner());
    const UAbilitySystemComponent* ASC = Avatar ? Avatar->GetAbilitySystemComponent() : nullptr;
    return !ASC || ASC->HasMatchingGameplayTag(ACTTags::State_Dead)
        || ASC->HasMatchingGameplayTag(ACTTags::State_HitReacting);
}

bool UACT_CombatStateComponent::CanMove() const
{
    // A cancel window permits ending the skill, not walking during root motion.
    return Source == EACT_Action::None && !IsLocked();
}

bool UACT_CombatStateComponent::CanRotate() const
{
    return Source != EACT_Action::Dodge && !IsLocked();
}

bool UACT_CombatStateComponent::CanReceiveHit() const
{
    const AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(GetOwner());
    const UAbilitySystemComponent* ASC = Avatar ? Avatar->GetAbilitySystemComponent() : nullptr;
    return ASC && !ASC->HasMatchingGameplayTag(ACTTags::State_Dead)
        && !ASC->HasMatchingGameplayTag(ACTTags::State_Invincible);
}
