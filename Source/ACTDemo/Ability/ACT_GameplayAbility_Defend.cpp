#include "Ability/ACT_GameplayAbility_Defend.h"
#include "Combat/ACT_GameplayTags.h"
#include "CoreGlobals.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemComponent.h"
#include "AlphaBlend.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Combat/ACT_DamageComponent.h"
#include "Combat/ACT_CombatInputComponent.h"
#include "Combat/ACT_AttackComponent.h"
#include "Combat/ACT_CombatStateComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Weapon/ACT_WeaponData.h"
#include "PoseSearch/PoseSearchDatabase.h"

UACT_GameplayAbility_Defend::UACT_GameplayAbility_Defend()
{
    SetAssetTags(FGameplayTagContainer(ACTTags::Ability_Defend));
    ActivationOwnedTags.AddTag(ACTTags::State_Defending);
}

bool UACT_GameplayAbility_Defend::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
    if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
    {
        return false;
    }

    const AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(ActorInfo->AvatarActor.Get());
    const UACT_DamageComponent* Defense = Avatar ? Avatar->GetDamageComponent() : nullptr;
    if (!Defense || !Defense->GetGuardWeapon() || !Avatar->GetCharacterMovement()->IsMovingOnGround())
    {
        return false;
    }

    const UACT_AttackComponent* Combo = Avatar->GetAttackComponent();
    return Avatar->GetCombatState()->CanDefend()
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
    UACT_DamageComponent* Defense = Avatar ? Avatar->GetDamageComponent() : nullptr;
    UACT_WeaponData* Data = Defense ? Defense->GetGuardWeapon() : nullptr;
    UACT_AttackComponent* Combo = Avatar ? Avatar->GetAttackComponent() : nullptr;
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

    UAbilityTask_WaitGameplayEvent* Release = WatchEvent(ACTTags::Event_Defend_Release, true, false);
    UAbilityTask_WaitGameplayEvent* Block = WatchEvent(ACTTags::Event_Block_React, true, false);
    UAbilityTask_WaitGameplayEvent* Perfect = WatchEvent(ACTTags::Event_Block_Perfect);
    UAbilityTask_WaitGameplayEvent* Recover = WatchEvent(ACTTags::Event_Block_Perfect_Recover);
    if (!Release || !Block || !Perfect || !Recover || !CommitAbility(Handle, ActorInfo, ActivationInfo))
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
    Perfect->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Defend::ReactToBlock);
    Perfect->ReadyForActivation();
    Recover->EventReceived.AddDynamic(this, &UACT_GameplayAbility_Defend::OnPerfectRecovery);
    Recover->ReadyForActivation();
    // Holding guard is independent of the optional entry animation.
    Avatar->SetDefenseMovement(true);
    if (UAnimInstance* Anim = ActorInfo->GetAnimInstance(); Anim && StartMontage)
    {
        Anim->Montage_Play(StartMontage, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, false);
    }
    bBlocking = true;
    ActorInfo->AbilitySystemComponent->AddLooseGameplayTag(ACTTags::State_Blocking);
}

void UACT_GameplayAbility_Defend::ReleaseGuard(FGameplayEventData Payload)
{
    if (!IsActive() || bEndingGuard || !bBlocking || bPerfectLocked)
    {
        return;
    }
    StopBlocking();
    if (!EndMontage)
    {
        FinishGuard();
        return;
    }

    UAbilityTask_PlayMontageAndWait* ExitTask = CreatePlayback(EndMontage);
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
    if (bPerfectLocked)
    {
        return;
    }
    if (bBlocking && Payload.EventTag == ACTTags::Event_Block_Perfect)
    {
        AACT_CharacterBase* Avatar = GetCombatAvatar();
        const UACT_WeaponData* Weapon = Avatar ? Avatar->GetDamageComponent()->GetGuardWeapon() : nullptr;
        UAnimInstance* Anim = CurrentActorInfo->GetAnimInstance();
        if (Anim && Weapon && Weapon->PerfectBlockMontage)
        {
            // Stop entry while it is still addressable, before the same slot group takes over.
            StopGuardMontages();
            if (!IsActive() || bEndingGuard || !bBlocking)
            {
                return;
            }

            UAnimMontage* Parry = Weapon->PerfectBlockMontage.Get();
            FAlphaBlendArgs ParryBlend;
            ParryBlend.BlendOption = Parry->BlendIn.GetBlendOption();
            ParryBlend.CustomCurve = Parry->BlendIn.GetCustomCurve();
            ParryBlend.BlendTime = FMath::Min(0.04f, Parry->BlendIn.GetBlendTime());
            if (Anim->Montage_PlayWithBlendIn(Parry, ParryBlend, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, false) > 0.0f)
            {
                if (!IsActive() || bEndingGuard || !bBlocking)
                {
                    return;
                }
                PerfectFeedback = Weapon->PerfectBlockMontage.Get();
                bPerfectLocked = true;
                FOnMontageEnded Ended;
                Ended.BindUObject(this, &UACT_GameplayAbility_Defend::OnPerfectMontageEnded, ++PerfectPlaybackId);
                Anim->Montage_SetEndDelegate(Ended, PerfectFeedback.Get());

                GetAbilitySystemComponentFromActorInfo()->AddLooseGameplayTag(ACTTags::State_Staggered_PerfectBlock);
                Avatar->ConsumeMovementInputVector();
                Avatar->GetCombatInput()->ClearPendingPress();
                return;
            }
        }
    }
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

void UACT_GameplayAbility_Defend::OnPerfectRecovery(FGameplayEventData Payload)
{
    RecoverPerfectBlock();
}

void UACT_GameplayAbility_Defend::OnPerfectMontageEnded(UAnimMontage* Montage, bool bInterrupted, uint32 PlaybackId)
{
    // A previous montage may finish blending out during a later perfect block.
    if (PlaybackId == PerfectPlaybackId && Montage == PerfectFeedback.Get())
    {
        RecoverPerfectBlock();
    }
}

void UACT_GameplayAbility_Defend::ClearPerfectBlock(bool bStopMontage)
{
    if (!bPerfectLocked)
    {
        return;
    }

    bPerfectLocked = false;
    UAnimMontage* Montage = PerfectFeedback.Get();
    PerfectFeedback.Reset();
    UAnimInstance* Anim = CurrentActorInfo ? CurrentActorInfo->GetAnimInstance() : nullptr;
    if (bStopMontage && Anim && Montage && Anim->Montage_IsActive(Montage))
    {
        Anim->Montage_Stop(0.05f, Montage);
    }
    if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
    {
        ASC->RemoveLooseGameplayTag(ACTTags::State_Staggered_PerfectBlock);
    }
}

void UACT_GameplayAbility_Defend::RecoverPerfectBlock()
{
    if (!bPerfectLocked || !IsActive() || bEndingGuard)
    {
        return;
    }

    // The notify unlocks actions. Only a held guard cuts the montage short.
    TWeakObjectPtr<UAnimMontage> RecoveryMontage = PerfectFeedback;
    ClearPerfectBlock(false);
    if (!IsActive() || bEndingGuard)
    {
        return;
    }

    AACT_CharacterBase* Avatar = GetCombatAvatar();
    if (!Avatar)
    {
        FinishGuard();
        return;
    }

    UACT_CombatInputComponent* Input = Avatar->GetCombatInput();
    Input->ConsumePerfectBlock();
    Input->ClearPendingPress();
    if (!Input->IsDefenseHeld() || Avatar->GetCombatState()->IsLocked()
        || !Avatar->GetDamageComponent()->GetGuardWeapon() || !Avatar->GetCharacterMovement()->IsMovingOnGround())
    {
        FinishGuard();
        return;
    }

    UAnimInstance* Anim = CurrentActorInfo ? CurrentActorInfo->GetAnimInstance() : nullptr;
    if (Anim && RecoveryMontage.IsValid() && Anim->Montage_IsActive(RecoveryMontage.Get()))
    {
        UE_LOG(LogTemp, Verbose, TEXT("[GuardPose] %s held recovery frame=%lld"), *GetNameSafe(Avatar), static_cast<long long>(GFrameCounter));
        Anim->Montage_Stop(0.05f, RecoveryMontage.Get());
    }
}

void UACT_GameplayAbility_Defend::StopBlocking()
{
    if (!bBlocking)
    {
        return;
    }
    bBlocking = false;
    if (AACT_CharacterBase* Avatar = GetCombatAvatar())
    {
        Avatar->GetCombatInput()->ConsumePerfectBlock();
    }
    if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
    {
        ASC->RemoveLooseGameplayTag(ACTTags::State_Blocking);
    }
    StopGuardMontages();
}

void UACT_GameplayAbility_Defend::StopGuardMontages()
{
    UAnimInstance* Anim = CurrentActorInfo->GetAnimInstance();
    if (Anim && StartMontage && StartMontage.Get() != PerfectFeedback.Get() && Anim->Montage_IsActive(StartMontage))
    {
        Anim->Montage_Stop(0.08f, StartMontage);
    }
    if (Anim && FeedbackMontage && FeedbackMontage.Get() != PerfectFeedback.Get() && Anim->Montage_IsPlaying(FeedbackMontage))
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
    ClearPerfectBlock(true);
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
