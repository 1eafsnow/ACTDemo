// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Ability/ACT_GameplayAbilityBase.h"
#include "ACT_GameplayAbility_Defend.generated.h"

class UAnimMontage;

UCLASS()
class ACTDEMO_API UACT_GameplayAbility_Defend : public UACT_GameplayAbilityBase
{
    GENERATED_BODY()

public:
    UACT_GameplayAbility_Defend();
    virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;

protected:
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
    UFUNCTION()
    void ReleaseGuard(FGameplayEventData Payload);

    UFUNCTION()
    void ReactToBlock(FGameplayEventData Payload);

    UFUNCTION()
    void FinishGuard();

    UFUNCTION()
    void InterruptGuard();

    UFUNCTION()
    void OnPerfectRecovery(FGameplayEventData Payload);

    void OnPerfectMontageEnded(UAnimMontage* Montage, bool bInterrupted, uint32 PlaybackId);
    void RecoverPerfectBlock();
    void ClearPerfectBlock(bool bStopMontage);
    void StopBlocking();
    void StopGuardMontages();

    UPROPERTY(Transient)
    TObjectPtr<UAnimMontage> StartMontage;

    UPROPERTY(Transient)
    TObjectPtr<UAnimMontage> EndMontage;

    UPROPERTY(Transient)
    TObjectPtr<UAnimMontage> FeedbackMontage;

    TWeakObjectPtr<UAnimMontage> PerfectFeedback;
    uint32 PerfectPlaybackId = 0;
    bool bPerfectLocked = false;

    bool bBlocking = false;
    bool bEndingGuard = false;
};
