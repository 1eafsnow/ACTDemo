#include "Ability/ACT_GameplayAbility_Defend.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Combat/ACT_DefenseComponent.h"
#include "Combo/ACT_ComboComponent.h"
#include "Combat/ACT_ActionTransitionComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Weapon/ACT_WeaponData.h"
#include "PoseSearch/PoseSearchDatabase.h"

UACT_GameplayAbility_Defend::UACT_GameplayAbility_Defend()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    SetAssetTags(FGameplayTagContainer(FGameplayTag::RequestGameplayTag(TEXT("Ability.Defend"))));
    ActivationOwnedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("State.Defending")));
}

bool UACT_GameplayAbility_Defend::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
    if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
    {
        return false;
    }

    const AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(ActorInfo->AvatarActor.Get());
    const UACT_DefenseComponent* Defense = Avatar ? Avatar->FindComponentByClass<UACT_DefenseComponent>() : nullptr;
    if (!Defense || !Defense->GetGuardWeapon() || !Avatar->GetCharacterMovement()->IsMovingOnGround())
    {
        return false;
    }

    const UACT_ComboComponent* Combo = Avatar->FindComponentByClass<UACT_ComboComponent>();
    return Avatar->GetActionTransition()->Allows(EACT_Action::Defend)
        && (!Combo || !Combo->IsComboActive() || Combo->OnRecoveryCancel.IsBound());
}

void UACT_GameplayAbility_Defend::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    bEndingGuard = false;
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
    if (!IsActive())
    {
        return;
    }

    AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(ActorInfo->AvatarActor.Get());
    UACT_DefenseComponent* Defense = Avatar ? Avatar->FindComponentByClass<UACT_DefenseComponent>() : nullptr;
    UACT_WeaponData* Data = Defense ? Defense->GetGuardWeapon() : nullptr;
    UACT_ComboComponent* Combo = Avatar ? Avatar->FindComponentByClass<UACT_ComboComponent>() : nullptr;
    if (!Data || !Avatar->GetCharacterMovement()->IsMovingOnGround() || (Combo && Combo->IsComboActive() && !Combo->OnRecoveryCancel.IsBound()))
    {
        InterruptGuard();
        return;
    }

    StartMontage = Data->DefendStartMontage;
    EndMontage = Data->DefendEndMontage;
    FeedbackMontage = Data->BlockReactMontage;
    if (!Data->DefenseDatabase)
    {
        UE_LOG(LogTemp, Warning, TEXT("%s has no defense database. Using normal locomotion."), *GetNameSafe(Data));
    }

    UAbilityTask_WaitGameplayEvent* Release = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, FGameplayTag::RequestGameplayTag(TEXT("Event.Defend.Release")), nullptr, true, true);
    UAbilityTask_WaitGameplayEvent* Block = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, FGameplayTag::RequestGameplayTag(TEXT("Event.Block.React")), nullptr, false, true);
    if (!Release || !Block || !CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        InterruptGuard();
        return;
    }

    if (Combo && Combo->IsComboActive())
    {
        FSimpleDelegate CancelAttack = Combo->OnRecoveryCancel;
        CancelAttack.ExecuteIfBound();
        if (!IsActive() || Combo->IsComboActive())
        {
            InterruptGuard();
            return;
        }
    }

    Release->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Defend::ReleaseGuard);
    Block->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Defend::ReactToBlock);
    Release->ReadyForActivation();
    Block->ReadyForActivation();
    // Holding guard is independent of the optional entry animation.
    Avatar->SetDefenseMovement(true);
    if (UAnimInstance* Anim = ActorInfo->GetAnimInstance(); Anim && StartMontage)
    {
        Anim->Montage_Play(StartMontage, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, false);
    }
    bBlocking = true;
    ActorInfo->AbilitySystemComponent->AddLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.Blocking")));
}

void UACT_GameplayAbility_Defend::ReleaseGuard(FGameplayEventData Payload)
{
    if (!IsActive() || bEndingGuard || !bBlocking)
    {
        return;
    }
    StopBlocking();
    if (!EndMontage)
    {
        FinishGuard();
        return;
    }

    UAbilityTask_PlayMontageAndWait* ExitTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, EndMontage);
    if (!ExitTask)
    {
        FinishGuard();
        return;
    }
    ExitTask->OnCompleted.AddDynamic(this, &UACT_GameplayAbility_Defend::FinishGuard);
    ExitTask->OnCancelled.AddDynamic(this, &UACT_GameplayAbility_Defend::InterruptGuard);
    ExitTask->OnInterrupted.AddDynamic(this, &UACT_GameplayAbility_Defend::InterruptGuard);
    ExitTask->ReadyForActivation();
}

void UACT_GameplayAbility_Defend::ReactToBlock(FGameplayEventData Payload)
{
    if (!bBlocking || !FeedbackMontage)
    {
        return;
    }
    if (StartMontage && FeedbackMontage->GetGroupName() == StartMontage->GetGroupName())
    {
        UE_LOG(LogTemp, Warning, TEXT("Block feedback requires a separate montage slot group."));
        return;
    }
    if (UAnimInstance* Anim = CurrentActorInfo->GetAnimInstance())
    {
        Anim->Montage_Play(FeedbackMontage, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, false);
    }
}

void UACT_GameplayAbility_Defend::StopBlocking()
{
    if (!bBlocking)
    {
        return;
    }
    bBlocking = false;
    if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
    {
        ASC->RemoveLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.Blocking")));
    }
    UAnimInstance* Anim = CurrentActorInfo->GetAnimInstance();
    if (Anim && StartMontage && Anim->Montage_IsActive(StartMontage))
    {
        Anim->Montage_Stop(0.08f, StartMontage);
    }
    if (Anim && FeedbackMontage && Anim->Montage_IsPlaying(FeedbackMontage))
    {
        Anim->Montage_Stop(0.05f, FeedbackMontage);
    }
}

void UACT_GameplayAbility_Defend::FinishGuard()
{
    if (IsActive() && !bEndingGuard)
    {
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
    }
}

void UACT_GameplayAbility_Defend::InterruptGuard()
{
    if (IsActive() && !bEndingGuard)
    {
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
    }
}

void UACT_GameplayAbility_Defend::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    if (bEndingGuard)
    {
        return;
    }
    bEndingGuard = true;
    StopBlocking();
    if (AACT_CharacterBase* Avatar = ActorInfo ? Cast<AACT_CharacterBase>(ActorInfo->AvatarActor.Get()) : nullptr)
    {
        Avatar->SetDefenseMovement(false);
    }
    StartMontage = nullptr;
    EndMontage = nullptr;
    FeedbackMontage = nullptr;
    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
