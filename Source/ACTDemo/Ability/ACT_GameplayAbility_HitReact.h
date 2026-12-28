// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Ability/ACT_GameplayAbilityBase.h"
#include "ACT_GameplayAbility_HitReact.generated.h"

class UAnimMontage;

/**
 * Plays a hit reaction montage.
 */
UCLASS()
class ACTDEMO_API UACT_GameplayAbility_HitReact : public UACT_GameplayAbilityBase
{
	GENERATED_BODY()

public:
    UACT_GameplayAbility_HitReact();

protected:
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

    // The montage played when the character receives a hit.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hit Reaction")
    TObjectPtr<UAnimMontage> HitReactMontage;

private:
    UFUNCTION()
    void HandleMontageCompleted();

    UFUNCTION()
    void HandleMontageInterrupted();
};
