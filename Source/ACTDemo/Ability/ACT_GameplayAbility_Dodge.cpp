#include "Ability/ACT_GameplayAbility_Dodge.h"
#include "Combat/ACT_GameplayTags.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Combat/ACT_CombatStateComponent.h"
#include "Combat/ACT_CombatInputComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "Combat/ACT_AttackComponent.h"
#include "Ability/ACT_GameplayAbility_Combo.h"
#include "GameFramework/CharacterMovementComponent.h"

UACT_GameplayAbility_Dodge::UACT_GameplayAbility_Dodge()
{
    SetAssetTags(FGameplayTagContainer(ACTTags::Ability_Dodge));
    ActivationOwnedTags.AddTag(ACTTags::State_Dodging);
    BlockAbilitiesWithTag.AddTag(ACTTags::Ability_Defend);
    BlockAbilitiesWithTag.AddTag(ACTTags::Ability_Attack_Combo);
}

bool UACT_GameplayAbility_Dodge::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
    if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
    {
        return false;
    }

    const AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(ActorInfo->AvatarActor.Get());
    if (!Avatar || !Avatar->GetCharacterMovement()->IsMovingOnGround())
    {
        return false;
    }

    const UACT_AttackComponent* Combo = Avatar->GetAttackComponent();
    return Avatar->GetCombatState()->CanDodge()
        && (!Combo || !Combo->IsComboActive() || Combo->OnRecoveryCancel.IsBound());
}

void UACT_GameplayAbility_Dodge::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    bEndingDodge = false;
    bInRecovery = false;
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
    if (!IsActive())
    {
        return;
    }

    AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(ActorInfo->AvatarActor.Get());
    if (!Avatar)
    {
        InterruptDodge();
        return;
    }

    const bool bHasInput = Avatar->HasMoveIntent();
    const bool bLocked = Avatar->IsTargetLocked();
    const FVector Intent = Avatar->GetMoveIntent().GetSafeNormal2D();
    EACT_DodgeDirection Direction = EACT_DodgeDirection::Backward;
    if (bHasInput)
    {
        const double RelativeYaw = FRotator::NormalizeAxis(Intent.Rotation().Yaw - Avatar->GetActorRotation().Yaw);
        const int32 Sector = (FMath::RoundToInt(RelativeYaw / 45.0) + 8) % 8;
        Direction = bLocked ? static_cast<EACT_DodgeDirection>(Sector) : EACT_DodgeDirection::Forward;
    }

    UAnimMontage* Montage = DodgeMontages.FindRef(Direction).Get();
    if (!IsValid(Montage))
    {
        UE_LOG(LogTemp, Warning, TEXT("Missing dodge montage for sector %d"), static_cast<int32>(Direction));
        InterruptDodge();
        return;
    }

    UAbilityTask_WaitGameplayEvent* Window = WatchEvent(ACTTags::Event_Dodge_Invincible, false, false);
    UAbilityTask_WaitGameplayEvent* Recovery = WatchEvent(ACTTags::Event_Dodge_Recovery, true, true);
    UAbilityTask_WaitGameplayEvent* Move = WatchEvent(ACTTags::Event_Move_Input, true, false);
    UAbilityTask_WaitGameplayEvent* CancelTask = WatchEvent(ACTTags::Event_Cancel, false, false);
    UAbilityTask_PlayMontageAndWait* Playback = CreatePlayback(Montage);
    if (!CancelTask || !Window || !Recovery || !Move || !Playback || !CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        InterruptDodge();
        return;
    }

    // Keep the attack intact if the dodge montage or ability cost is unavailable.
    if (UACT_AttackComponent* Combo = Avatar->GetAttackComponent())
    {
        FSimpleDelegate CancelAttack = Combo->OnRecoveryCancel;
        CancelAttack.ExecuteIfBound();
        if (!IsActive() || bEndingDodge)
        {
            return;
        }
    }

    FGameplayTagContainer DefenseTags(ACTTags::Ability_Defend);
    GetAbilitySystemComponentFromActorInfo()->CancelAbilities(&DefenseTags, nullptr, this);

    Avatar->GetCombatState()->BeginAction(EACT_Action::Dodge);
    CancelTask->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Dodge::HandleRecoveryInput);
    CancelTask->ReadyForActivation();
    Window->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Dodge::HandleWindow);
    Window->ReadyForActivation();
    Recovery->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Dodge::HandleRecoveryInput);
    Move->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Dodge::HandleRecoveryInput);
    Recovery->ReadyForActivation();
    Move->ReadyForActivation();
    Playback->OnCompleted.AddDynamic(this, &UACT_GameplayAbility_Dodge::CompleteDodge);
    Playback->OnInterrupted.AddDynamic(this, &UACT_GameplayAbility_Dodge::InterruptDodge);
    Playback->OnCancelled.AddDynamic(this, &UACT_GameplayAbility_Dodge::InterruptDodge);

    Avatar->ConsumeMovementInputVector();
    Avatar->GetCharacterMovement()->StopMovementImmediately();
    if (bHasInput && !bLocked)
    {
        Avatar->SetActorRotation(FRotator(0.0, Intent.Rotation().Yaw, 0.0));
    }
    Playback->ReadyForActivation();
}

void UACT_GameplayAbility_Dodge::HandleWindow(FGameplayEventData Payload)
{
    if (!bEndingDodge && IsActive())
    {
        SetInvincible(Payload.EventTag == ACTTags::Event_Dodge_Invincible_Open);
    }
}

void UACT_GameplayAbility_Dodge::HandleRecoveryInput(FGameplayEventData Payload)
{
    if (bEndingDodge || !IsActive())
    {
        return;
    }

    AACT_CharacterBase* Avatar = GetCombatAvatar();
    if (!Avatar)
    {
        return;
    }

    UACT_CombatStateComponent* Rules = Avatar->GetCombatState();
    if (Payload.EventTag == ACTTags::Event_Dodge_Recovery)
    {
        Rules->OpenRecovery();
    }
    else if (Payload.EventTag != ACTTags::Event_Move_Input
        && !Rules->ApplyWindow(Payload.EventTag))
    {
        return;
    }

    // Once GAS releases the group block, each ability still checks its own channel.
    if (!bInRecovery && (Rules->CanAttack() || Rules->CanDefend()))
    {
        bInRecovery = true;
        SetShouldBlockOtherAbilities(false);
        ActionActivatedHandle = GetAbilitySystemComponentFromActorInfo()->AbilityActivatedCallbacks.AddUObject(
            this, &UACT_GameplayAbility_Dodge::HandleActionActivated);
    }

    if (Avatar->GetCombatInput()->Flush() || bEndingDodge || !IsActive())
    {
        return;
    }

    if (Rules->Allows(EACT_Action::Move) && Avatar->HasMoveIntent())
    {
        InterruptDodge();
    }
}

void UACT_GameplayAbility_Dodge::HandleActionActivated(UGameplayAbility* Action)
{
    if (bInRecovery && Action && Action != this && (Action->IsA<UACT_GameplayAbility_Combo>() || Action->GetAssetTags().HasAny(BlockAbilitiesWithTag)))
    {
        InterruptDodge();
    }
}

void UACT_GameplayAbility_Dodge::SetInvincible(bool bEnabled)
{
    if (bOwnsInvincibility == bEnabled)
    {
        return;
    }

    bOwnsInvincibility = bEnabled;
    if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
    {
        const FGameplayTag Tag = ACTTags::State_Invincible;
        if (bEnabled)
        {
            ASC->AddLooseGameplayTag(Tag);
        }
        else
        {
            ASC->RemoveLooseGameplayTag(Tag);
        }
    }
}

void UACT_GameplayAbility_Dodge::CompleteDodge()
{
    if (IsActive() && !bEndingDodge)
    {
        TWeakObjectPtr<AACT_CharacterBase> Avatar = GetCombatAvatar();
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
        if (Avatar.IsValid())
        {
            Avatar->GetCombatInput()->Flush();
        }
    }
}

void UACT_GameplayAbility_Dodge::InterruptDodge()
{
    if (IsActive() && !bEndingDodge)
    {
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
    }
}

void UACT_GameplayAbility_Dodge::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    if (bEndingDodge)
    {
        return;
    }
    bEndingDodge = true;
    bInRecovery = false;
    if (ActionActivatedHandle.IsValid())
    {
        if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
        {
            ASC->AbilityActivatedCallbacks.Remove(ActionActivatedHandle);
        }
        ActionActivatedHandle.Reset();
    }
    SetInvincible(false);
    if (AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(ActorInfo->AvatarActor.Get()))
    {
        Avatar->GetCombatState()->EndAction(EACT_Action::Dodge);
    }
    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
