#include "Ability/ACT_GameplayAbility_Defend.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Combat/ACT_DefenseComponent.h"
#include "Combo/ACT_ComboComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Weapon/ACT_WeaponData.h"

UACT_GameplayAbility_Defend::UACT_GameplayAbility_Defend()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    SetAssetTags(FGameplayTagContainer(FGameplayTag::RequestGameplayTag(TEXT("Ability.Defend"))));
    ActivationOwnedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("State.Defending")));
    ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("State.Dodging")));
    BlockAbilitiesWithTag.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Attack.Combo")));
}

void UACT_GameplayAbility_Defend::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    bEndingGuard = false;
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
    if (!IsActive())
    {
        return;
    }

    ACharacter* Avatar = Cast<ACharacter>(ActorInfo->AvatarActor.Get());
    UACT_DefenseComponent* Defense = Avatar ? Avatar->FindComponentByClass<UACT_DefenseComponent>() : nullptr;
    UACT_WeaponData* Data = Defense ? Defense->GetGuardWeapon() : nullptr;
    UACT_ComboComponent* Combo = Avatar ? Avatar->FindComponentByClass<UACT_ComboComponent>() : nullptr;
    if (!Data || !Avatar->GetCharacterMovement()->IsMovingOnGround() || (Combo && Combo->IsComboActive() && !Combo->OnRecoveryCancel.IsBound()))
    {
        InterruptGuard();
        return;
    }

    GuardMontage = Data->DefendMontage;
    FeedbackMontage = Data->BlockReactMontage;
    if (!GuardMontage || GuardMontage->GetSectionIndex(TEXT("Start")) == INDEX_NONE || GuardMontage->GetSectionIndex(TEXT("Loop")) == INDEX_NONE || GuardMontage->GetSectionIndex(TEXT("End")) == INDEX_NONE)
    {
        UE_LOG(LogTemp, Warning, TEXT("%s needs a defense montage with Start, Loop and End sections."), *GetNameSafe(Data));
        InterruptGuard();
        return;
    }

    UAbilityTask_WaitGameplayEvent* Release = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, FGameplayTag::RequestGameplayTag(TEXT("Event.Defend.Release")), nullptr, true, true);
    UAbilityTask_WaitGameplayEvent* Block = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, FGameplayTag::RequestGameplayTag(TEXT("Event.Block.React")), nullptr, false, true);
    UAbilityTask_PlayMontageAndWait* Playback = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, GuardMontage, 1.0f, TEXT("Start"), true);
    if (!Release || !Block || !Playback || !CommitAbility(Handle, ActorInfo, ActivationInfo))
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
    Playback->OnCompleted.AddDynamic(this, &UACT_GameplayAbility_Defend::FinishGuard);
    Playback->OnInterrupted.AddDynamic(this, &UACT_GameplayAbility_Defend::InterruptGuard);
    Playback->OnCancelled.AddDynamic(this, &UACT_GameplayAbility_Defend::InterruptGuard);
    Playback->ReadyForActivation();
    if (!IsActive() || bEndingGuard)
    {
        return;
    }

    UAnimInstance* Anim = ActorInfo->GetAnimInstance();
    if (!Anim || !Anim->Montage_IsPlaying(GuardMontage))
    {
        InterruptGuard();
        return;
    }
    Anim->Montage_SetNextSection(TEXT("Start"), TEXT("Loop"), GuardMontage);
    Anim->Montage_SetNextSection(TEXT("Loop"), TEXT("Loop"), GuardMontage);
    Anim->Montage_SetNextSection(TEXT("End"), NAME_None, GuardMontage);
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
    UAnimInstance* Anim = CurrentActorInfo->GetAnimInstance();
    if (Anim && Anim->Montage_IsPlaying(GuardMontage))
    {
        Anim->Montage_JumpToSection(TEXT("End"), GuardMontage);
    }
    else
    {
        FinishGuard();
    }
}

void UACT_GameplayAbility_Defend::ReactToBlock(FGameplayEventData Payload)
{
    if (!bBlocking || !FeedbackMontage || !GuardMontage)
    {
        return;
    }
    if (FeedbackMontage->GetGroupName() == GuardMontage->GetGroupName())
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
    if (Anim && FeedbackMontage && FeedbackMontage != GuardMontage && Anim->Montage_IsPlaying(FeedbackMontage))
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
    GuardMontage = nullptr;
    FeedbackMontage = nullptr;
    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
