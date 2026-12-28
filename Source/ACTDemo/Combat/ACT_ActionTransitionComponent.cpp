#include "Combat/ACT_ActionTransitionComponent.h"

UACT_ActionTransitionComponent::UACT_ActionTransitionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UACT_ActionTransitionComponent::BeginAction(EACT_Action Action)
{
    Source = Action;
    ExplicitMask = 0;
    OpenMask = 0;
    bRecovery = false;
}

void UACT_ActionTransitionComponent::EndAction(EACT_Action Action)
{
    if (Source == Action)
    {
        BeginAction(EACT_Action::None);
    }
}

void UACT_ActionTransitionComponent::OpenRecovery()
{
    bRecovery = true;
}

bool UACT_ActionTransitionComponent::ApplyWindow(FGameplayTag Event)
{
    struct FWindow
    {
        EACT_Action Target;
        FGameplayTag Open;
        FGameplayTag Close;
    };

    static const FWindow Windows[] =
    {
        { EACT_Action::Attack, FGameplayTag::RequestGameplayTag(TEXT("Event.Cancel.Attack.Open")),
          FGameplayTag::RequestGameplayTag(TEXT("Event.Cancel.Attack.Close")) },
        { EACT_Action::Dodge, FGameplayTag::RequestGameplayTag(TEXT("Event.Cancel.Dodge.Open")),
          FGameplayTag::RequestGameplayTag(TEXT("Event.Cancel.Dodge.Close")) },
        { EACT_Action::Defend, FGameplayTag::RequestGameplayTag(TEXT("Event.Cancel.Defend.Open")),
          FGameplayTag::RequestGameplayTag(TEXT("Event.Cancel.Defend.Close")) },
        { EACT_Action::Move, FGameplayTag::RequestGameplayTag(TEXT("Event.Cancel.Move.Open")),
          FGameplayTag::RequestGameplayTag(TEXT("Event.Cancel.Move.Close")) },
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

bool UACT_ActionTransitionComponent::Allows(EACT_Action Target) const
{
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
