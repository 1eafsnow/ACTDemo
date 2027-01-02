// Fill out your copyright notice in the Description page of Project Settings.

#include "Ability/ACT_GameplayAbility_Combo.h"
#include "Combat/ACT_GameplayTags.h"
#include "Combat/ACT_AttackComponent.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Character/ACT_CharacterBase.h"
#include "Combat/ACT_CombatStateComponent.h"
#include "Combat/ACT_CombatInputComponent.h"
#include "Weapon/ACT_EquipmentComponent.h"
#include "Weapon/ACT_Weapon.h"
#include "Debug/ACT_Debug.h"

UACT_GameplayAbility_Combo::UACT_GameplayAbility_Combo()
{
    SetAssetTags(FGameplayTagContainer(ACTTags::Ability_Attack_Combo));
    ActivationOwnedTags.AddTag(ACTTags::State_Attacking);
}

bool UACT_GameplayAbility_Combo::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
    if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
    {
        return false;
    }

    const AACT_CharacterBase* CharacterBase = ActorInfo ? Cast<AACT_CharacterBase>(ActorInfo->AvatarActor.Get()) : nullptr;

    if (!CharacterBase)
    {
        return false;
    }

    if (!CharacterBase->GetCombatState()->CanAttack())
    {
        return false;
    }

    const UACT_EquipmentComponent* Equipment = CharacterBase->GetEquipmentComponent();

    if (!IsValid(Equipment) || !IsValid(Equipment->GetEquippedWeapon()))
    {
        return false;
    }

    return IsValid(Equipment->GetWeaponComboData());
}

void UACT_GameplayAbility_Combo::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!IsActive())
    {
        return;
    }

    bEndingAbility = false;
    bOwnsCombo = false;
    ActiveAttack = nullptr;
    ActiveMontage = nullptr;

    if (!ActorInfo || !ActorInfo->AvatarActor.IsValid() || !EntryInputTag.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("Combo ability is missing an avatar or entry input tag."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    ActiveAttack = GetCombatAvatar() ? GetCombatAvatar()->GetAttackComponent() : nullptr;

    if (!ActiveAttack || ActiveAttack->IsComboActive())
    {
        UE_LOG(LogTemp, Warning, TEXT("Combo component is unavailable or already active."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    if (!StartWindowEventTasks())
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to start combo event tasks."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    AACT_CharacterBase* CharacterBase = Cast<AACT_CharacterBase>(ActorInfo->AvatarActor.Get());
    UACT_EquipmentComponent* Equipment = CharacterBase ? CharacterBase->GetEquipmentComponent() : nullptr;

    if (!IsValid(Equipment) || !IsValid(Equipment->GetEquippedWeapon()))
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot start a combo without an equipped weapon."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    UACT_ComboData* SelectedComboData = Equipment->GetWeaponComboData();

    if (!IsValid(SelectedComboData))
    {
        UE_LOG(LogTemp, Warning, TEXT("The equipped weapon has no combo data."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    FACT_ComboNode EntryAttack;
    if (!ActiveAttack->StartCombo(SelectedComboData, EntryInputTag, EntryAttack))
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to find the combo entry attack."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    bOwnsCombo = true;
    CharacterBase->GetCombatState()->BeginAction(EACT_Action::Attack);

    if (!StartFirstAttack(EntryAttack) && IsActive() && !bEndingAbility)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
    }
}

bool UACT_GameplayAbility_Combo::StartWindowEventTasks()
{
    UAbilityTask_WaitGameplayEvent* Attacks = WatchEvent(ACTTags::Event_Attack, false);
    UAbilityTask_WaitGameplayEvent* Combo = WatchEvent(ACTTags::Event_Combo, false);
    UAbilityTask_WaitGameplayEvent* Cancel = WatchEvent(ACTTags::Event_Cancel, false);
    UAbilityTask_WaitGameplayEvent* Move = WatchEvent(ACTTags::Event_Move_Input);
    if (!Attacks || !Combo || !Cancel || !Move)
    {
        return false;
    }

    Attacks->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Combo::HandleAttackEvent);
    Combo->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Combo::HandleComboEvent);
    Cancel->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Combo::HandleTransition);
    Move->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Combo::HandleMoveInput);
    Attacks->ReadyForActivation();
    Combo->ReadyForActivation();
    Cancel->ReadyForActivation();
    Move->ReadyForActivation();
    return true;
}

void UACT_GameplayAbility_Combo::HandleAttackEvent(FGameplayEventData Payload)
{
    if (ActiveAttack && bOwnsCombo && !bEndingAbility)
    {
        ActiveAttack->HandleAttackWindow(Payload.EventTag);
    }
}

void UACT_GameplayAbility_Combo::HandleComboEvent(FGameplayEventData Payload)
{
    if (!ActiveAttack || !bOwnsCombo || bEndingAbility)
    {
        return;
    }
    if (GetCombatAvatar() && !GetCombatAvatar()->IsPlayerControlled())
    {
        UE_LOG(LogTemp, Display, TEXT("[AICombo] node=%s event=%s"),
            *ActiveAttack->GetCurrentNodeId().ToString(), *Payload.EventTag.ToString());
    }
    if (Payload.EventTag == ACTTags::Event_Combo_Window_Open)
    {
        ActiveAttack->OpenInputWindow();
        if (ActiveAttack->OnComboDecision.IsBound())
        {
            TryCommitBufferedInput();
            return;
        }
        if (AACT_CharacterBase* Avatar = GetCombatAvatar())
        {
            Avatar->GetCombatInput()->Flush();
        }
    }
    else if (Payload.EventTag == ACTTags::Event_Combo_Window_Close)
    {
        ActiveAttack->CloseInputWindow();
    }
    else if (Payload.EventTag == ACTTags::Event_Combo_Transition)
    {
        HandleTransition(Payload);
    }
    else if (Payload.EventTag == ACTTags::Event_Combo_Input)
    {
        TryCommitBufferedInput();
    }
}

bool UACT_GameplayAbility_Combo::StartFirstAttack(const FACT_ComboNode& AttackNode)
{
    if (!ActiveAttack || !AttackNode.Montage)
    {
        return false;
    }

    if (!AttackNode.SectionName.IsNone() && AttackNode.Montage->GetSectionIndex(AttackNode.SectionName) == INDEX_NONE)
    {
        UE_LOG(LogTemp, Warning, TEXT("Combo section %s does not exist."), *AttackNode.SectionName.ToString());
        return false;
    }

    if (!CommitAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo))
    {
        return false;
    }

    UAbilityTask_PlayMontageAndWait* MontageTask = CreatePlayback(AttackNode.Montage, AttackNode.SectionName);

    if (!MontageTask)
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to create combo montage task."));
        return false;
    }

    MontageTask->OnCompleted.AddDynamic(this, &UACT_GameplayAbility_Combo::HandleMontageCompleted);
    MontageTask->OnCancelled.AddDynamic(this, &UACT_GameplayAbility_Combo::HandleMontageCancelled);
    MontageTask->OnInterrupted.AddDynamic(this, &UACT_GameplayAbility_Combo::HandleMontageCancelled);

    ActiveMontage = AttackNode.Montage;
    MontageTask->ReadyForActivation();

    if (!IsActive() || bEndingAbility || !ActiveAttack)
    {
        return false;
    }

    if (!ActiveAttack->ConfirmAttack(true))
    {
        return false;
    }

    // Keep guard until the first attack is confirmed.
    FGameplayTagContainer DefenseTags(ACTTags::Ability_Defend);
    GetAbilitySystemComponentFromActorInfo()->CancelAbilities(&DefenseTags, nullptr, this);
    if (!IsActive() || bEndingAbility || !ActiveAttack)
    {
        return false;
    }

    ActiveAttack->NotifyAttackStarted();
    return true;
}

bool UACT_GameplayAbility_Combo::TransitionToAttack(const FACT_ComboNode& AttackNode)
{
    if (!ActiveAttack || !ActiveMontage || AttackNode.Montage != ActiveMontage || AttackNode.SectionName.IsNone())
    {
        UE_LOG(LogTemp, Warning, TEXT("The next attack must use a section in the active montage."));
        return false;
    }

    if (ActiveMontage->GetSectionIndex(AttackNode.SectionName) == INDEX_NONE)
    {
        UE_LOG(LogTemp, Warning, TEXT("Combo section %s does not exist."), *AttackNode.SectionName.ToString());
        return false;
    }

    UAnimInstance* AnimInstance = CurrentActorInfo && CurrentActorInfo->SkeletalMeshComponent.IsValid() ? CurrentActorInfo->SkeletalMeshComponent->GetAnimInstance() : nullptr;

    if (!AnimInstance || !AnimInstance->Montage_IsPlaying(ActiveMontage))
    {
        UE_LOG(LogTemp, Warning, TEXT("The combo montage is not playing."));
        return false;
    }

    if (!ActiveAttack->ConfirmAttack(true))
    {
        return false;
    }

    if (AACT_CharacterBase* Avatar = GetCombatAvatar())
    {
        Avatar->GetCombatState()->BeginAction(EACT_Action::Attack);
    }
    ActiveAttack->CloseAttackWindows();
    ActiveAttack->OnRecoveryCancel.Unbind();
    AnimInstance->Montage_JumpToSection(AttackNode.SectionName, ActiveMontage);
    if (ActiveAttack && ActiveAttack->OnComboDecision.IsBound())
    {
        UE_LOG(LogTemp, Display, TEXT("[AICombo] requested=%s current=%s"), *AttackNode.SectionName.ToString(),
            *AnimInstance->Montage_GetCurrentSection(ActiveMontage).ToString());
    }
    if (!ActiveAttack || !IsActive() || bEndingAbility)
    {
        return false;
    }
    ActiveAttack->NotifyAttackStarted();
    return true;
}

void UACT_GameplayAbility_Combo::HandleTransition(FGameplayEventData Payload)
{
    AACT_CharacterBase* Avatar = GetCombatAvatar();
    if (!Avatar || !ActiveAttack || !bOwnsCombo || bEndingAbility)
    {
        return;
    }

    UACT_CombatStateComponent* Rules = Avatar->GetCombatState();
    const bool bTransition = Payload.EventTag == ACTTags::Event_Combo_Transition;
    if (ActiveAttack->OnComboDecision.IsBound() && !ActiveAttack->IsInputWindowOpen()
        && (bTransition || Payload.EventTag == ACTTags::Event_Cancel_Attack_Open))
    {
        // AI can decide at the transition notify even after the player's buffer closed.
        ActiveAttack->OpenInputWindow();
    }
    if (bTransition)
    {
        if (!ActiveAttack->IsInputWindowOpen())
        {
            return;
        }
        Rules->OpenRecovery();
    }
    else if (!Rules->ApplyWindow(Payload.EventTag))
    {
        return;
    }

    const bool bInterruptible = Rules->Allows(EACT_Action::Move)
        || Rules->CanDodge() || Rules->CanDefend();
    if (bInterruptible)
    {
        ActiveAttack->OnRecoveryCancel.BindUObject(this, &UACT_GameplayAbility_Combo::CancelRecovery);
    }
    else
    {
        ActiveAttack->OnRecoveryCancel.Unbind();
    }

    if (Avatar->GetCombatInput()->Flush(true) || !IsActive() || bEndingAbility)
    {
        return;
    }
    TryCommitBufferedInput();
    if (IsActive() && !bEndingAbility && ActiveAttack && ActiveAttack->OnRecoveryCancel.IsBound())
    {
        Avatar->GetCombatInput()->Flush();
        TryCancelForMovement();
    }
}

void UACT_GameplayAbility_Combo::TryCommitBufferedInput()
{
    if (!ActiveAttack || !bOwnsCombo || bEndingAbility || !GetCombatAvatar() || !GetCombatAvatar()->GetCombatState()->CanAttack())
    {
        return;
    }

    FACT_ComboNode NextAttack;

    if (!ActiveAttack->CommitTransition(NextAttack))
    {
        return;
    }

    if (!TransitionToAttack(NextAttack) && IsActive() && !bEndingAbility)
    {
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
    }
}

void UACT_GameplayAbility_Combo::HandleMontageCompleted()
{
    if (!bEndingAbility)
    {
        TWeakObjectPtr<AACT_CharacterBase> Avatar = GetCombatAvatar();
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
        if (Avatar.IsValid())
        {
            Avatar->GetCombatInput()->Flush();
        }
    }
}

void UACT_GameplayAbility_Combo::HandleMontageCancelled()
{
    if (!bEndingAbility)
    {
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
    }
}

void UACT_GameplayAbility_Combo::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    if (bEndingAbility)
    {
        return;
    }

    bEndingAbility = true;

    if (ActiveAttack && bOwnsCombo)
    {
        ActiveAttack->OnRecoveryCancel.Unbind();
        if (AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(ActorInfo->AvatarActor.Get()))
        {
            Avatar->GetCombatState()->EndAction(EACT_Action::Attack);
        }
        ActiveAttack->EndCombo();
    }

    bOwnsCombo = false;
    ActiveMontage = nullptr;
    ActiveAttack = nullptr;

    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UACT_GameplayAbility_Combo::HandleMoveInput(FGameplayEventData Payload)
{
    TryCancelForMovement();
}

void UACT_GameplayAbility_Combo::TryCancelForMovement()
{
    if (!IsActive() || bEndingAbility || !ActiveAttack || !ActiveAttack->OnRecoveryCancel.IsBound())
    {
        return;
    }

    AACT_CharacterBase* CharacterBase = GetCombatAvatar();

    if (!CharacterBase || !CharacterBase->HasMoveIntent() || !CharacterBase->GetCombatState()->Allows(EACT_Action::Move))
    {
        return;
    }

    CancelRecovery();
}

void UACT_GameplayAbility_Combo::CancelRecovery()
{
    if (!IsActive() || bEndingAbility || !ActiveAttack || !ActiveAttack->OnRecoveryCancel.IsBound())
    {
        return;
    }

    if (ActiveAttack && bOwnsCombo)
    {
        ActiveAttack->StartResumeWindow();
    }

    EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}
