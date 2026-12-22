// Fill out your copyright notice in the Description page of Project Settings.


#include "Ability/ACT_GameplayAbility_HitReact.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"
#include "Debug/ACT_Debug.h"

UACT_GameplayAbility_HitReact::UACT_GameplayAbility_HitReact()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    bRetriggerInstancedAbility = true;
    CancelAbilitiesWithTag.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Defend")));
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

    UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, HitReactMontage, 1.0f, NAME_None, true);

    if (!MontageTask)
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to create hit reaction montage task."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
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
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
    }
}

void UACT_GameplayAbility_HitReact::HandleMontageInterrupted()
{
    if (IsActive())
    {
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
    }
}
