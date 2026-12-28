#include "Combat/ACT_CombatStateComponent.h"
#include "Combat/ACT_GameplayTags.h"
#include "Character/ACT_CharacterBase.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Combat/ACT_CombatInputComponent.h"
#include "Combat/ACT_AttackComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

UACT_CombatStateComponent::UACT_CombatStateComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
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
        || ASC->HasMatchingGameplayTag(ACTTags::State_Staggered)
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

void UACT_CombatStateComponent::BeginStagger(FVector Displacement, float PushSeconds, float Duration)
{
    AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(GetOwner());
    UAbilitySystemComponent* ASC = Avatar ? Avatar->GetAbilitySystemComponent() : nullptr;
    if (!ASC || !Avatar->HasAuthority() || ASC->HasMatchingGameplayTag(ACTTags::State_Dead))
    {
        return;
    }

    StaggerElapsed = 0.0f;
    StaggerDuration = FMath::Max(0.05f, Duration);
    PushDuration = FMath::Clamp(PushSeconds, 0.01f, StaggerDuration);
    PushOffset = Displacement;
    if (!bStaggered)
    {
        bStaggered = true;
        ASC->AddLooseGameplayTag(ACTTags::State_Staggered);
    }

    Avatar->GetCombatInput()->ClearPendingPress();
    Avatar->GetCombatInput()->ConsumePerfectBlock();
    Avatar->GetAttackComponent()->ClearResumeWindow();
    Avatar->GetAttackComponent()->CloseAttackWindows();
    FGameplayTagContainer Cancel;
    Cancel.AddTag(ACTTags::Ability_Attack_Combo);
    Cancel.AddTag(ACTTags::Ability_Defend);
    Cancel.AddTag(ACTTags::Ability_Dodge);
    ASC->CancelAbilities(&Cancel);

    Avatar->ConsumeMovementInputVector();
    if (AAIController* AI = Cast<AAIController>(Avatar->GetController()))
    {
        AI->StopMovement();
        UBrainComponent* Brain = AI->GetBrainComponent();
        if (Brain && Brain->IsRunning() && !Brain->IsPaused())
        {
            PausedBrain = Brain;
            Brain->PauseLogic(TEXT("Parried"));
        }
    }
    UCharacterMovementComponent* Movement = Avatar->GetCharacterMovement();
    Movement->Velocity.X = 0.0f;
    Movement->Velocity.Y = 0.0f;
    SetComponentTickEnabled(true);
}

void UACT_CombatStateComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!bStaggered)
    {
        return;
    }

    const float Previous = StaggerElapsed;
    StaggerElapsed += DeltaTime;
    if (Previous < PushDuration && !PushOffset.IsNearlyZero())
    {
        const float Before = 1.0f - Previous / PushDuration;
        const float After = FMath::Max(0.0f, 1.0f - StaggerElapsed / PushDuration);
        const FVector Delta = PushOffset * (Before * Before - After * After);
        FHitResult Hit;
        GetOwner()->AddActorWorldOffset(Delta, true, &Hit);
        if (Hit.bBlockingHit)
        {
            PushOffset = FVector::ZeroVector;
        }
    }
    if (StaggerElapsed >= StaggerDuration)
    {
        EndStagger(true);
    }
}

void UACT_CombatStateComponent::EndStagger(bool bResumeInput)
{
    if (!bStaggered)
    {
        return;
    }
    bStaggered = false;
    SetComponentTickEnabled(false);
    AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(GetOwner());
    UAbilitySystemComponent* ASC = Avatar ? Avatar->GetAbilitySystemComponent() : nullptr;
    TWeakObjectPtr<UBrainComponent> Brain = PausedBrain;
    PausedBrain.Reset();
    if (!IsValid(ASC))
    {
        return;
    }
    ASC->RemoveLooseGameplayTag(ACTTags::State_Staggered);
    if (bResumeInput && !ASC->HasMatchingGameplayTag(ACTTags::State_Dead))
    {
        if (Brain.IsValid() && Brain->GetOwner() == Avatar->GetController() && Brain->IsPaused())
        {
            Brain->ResumeLogic(TEXT("Parry recovery"));
        }
        Avatar->GetCombatInput()->Flush();
    }
}

void UACT_CombatStateComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    EndStagger(false);
    Super::EndPlay(EndPlayReason);
}
