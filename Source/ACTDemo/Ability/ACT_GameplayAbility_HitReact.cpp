// Fill out your copyright notice in the Description page of Project Settings.

#include "Ability/ACT_GameplayAbility_HitReact.h"
#include "Combat/ACT_GameplayTags.h"
#include "GameFramework/Controller.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Combat/ACT_AttackComponent.h"
#include "Combat/ACT_CombatInputComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"
#include "Debug/ACT_Debug.h"

UACT_GameplayAbility_HitReact::UACT_GameplayAbility_HitReact()
{
    bRetriggerInstancedAbility = true;
    SetAssetTags(FGameplayTagContainer(ACTTags::Ability_HitReact));
    ActivationOwnedTags.AddTag(ACTTags::State_HitReacting);
    CancelAbilitiesWithTag.AddTag(ACTTags::Ability_Attack_Combo);
    CancelAbilitiesWithTag.AddTag(ACTTags::Ability_Dodge);
    CancelAbilitiesWithTag.AddTag(ACTTags::Ability_Defend);
}

void UACT_GameplayAbility_HitReact::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!IsActive())
    {
        return;
    }

    if (!ActorInfo || !ActorInfo->AvatarActor.IsValid() || !IsValid(HitReactMontage))
    {
        UE_LOG(LogTemp, Warning, TEXT("Hit reaction ability is missing an avatar or montage."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    UAbilityTask_PlayMontageAndWait* MontageTask = CreatePlayback(HitReactMontage);

    if (!MontageTask)
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to create hit reaction montage task."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    if (AACT_CharacterBase* Avatar = GetCombatAvatar())
    {
        Avatar->GetCombatInput()->ClearPendingPress();
        Avatar->GetAttackComponent()->ClearResumeWindow();
        Avatar->ConsumeMovementInputVector();
        if (AController* Controller = Avatar->GetController(); Controller && !Avatar->IsPlayerControlled())
        {
            Controller->StopMovement();
        }
        UCharacterMovementComponent* Movement = Avatar->GetCharacterMovement();
        if (Movement->IsMovingOnGround())
        {
            Movement->Velocity.X = 0.0f;
            Movement->Velocity.Y = 0.0f;
        }
    }

    MontageTask->OnCompleted.AddDynamic(this, &UACT_GameplayAbility_HitReact::HandleMontageCompleted);
    MontageTask->OnInterrupted.AddDynamic(this, &UACT_GameplayAbility_HitReact::HandleMontageInterrupted);
    MontageTask->OnCancelled.AddDynamic(this, &UACT_GameplayAbility_HitReact::HandleMontageInterrupted);
    MontageTask->ReadyForActivation();
}

void UACT_GameplayAbility_HitReact::HandleMontageCompleted()
{
    if (IsActive())
    {
        TWeakObjectPtr<AACT_CharacterBase> Avatar = GetCombatAvatar();
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
        if (Avatar.IsValid())
        {
            Avatar->GetCombatInput()->Flush();
        }
    }
}

void UACT_GameplayAbility_HitReact::HandleMontageInterrupted()
{
    if (IsActive())
    {
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
    }
}
