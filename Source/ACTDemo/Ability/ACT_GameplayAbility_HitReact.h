// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Ability/ACT_GameplayAbilityBase.h"
#include "ACT_GameplayAbility_HitReact.generated.h"

class AACT_CharacterBase;
class UAnimMontage;
class UNiagaraSystem;
class USoundBase;

/**
 * Handles normal hit reactions and terminal death presentation.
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

    // Full-body, in-place recoil. The combat state controls displacement and recovery.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry")
    TObjectPtr<UAnimMontage> ParriedMontage;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
    TObjectPtr<UAnimMontage> DeathMontage;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death", meta = (ClampMin = "0.1"))
    float DeathPlayRate = 1.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
    bool bHoldDeathPose = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
    TObjectPtr<UNiagaraSystem> DeathEffect;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
    FName DeathEffectSocket = NAME_None;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
    FVector DeathEffectOffset = FVector::ZeroVector;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
    TObjectPtr<USoundBase> DeathSound;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
    bool bIgnorePawnCollisionOnDeath = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Death")
    bool bRagdollIfMissingMontage = true;

    UFUNCTION(BlueprintImplementableEvent, Category = "Death")
    void OnDeathStarted(const FGameplayEventData& DeathData);

private:
    void RegisterReactionTriggers();
    virtual void PostLoad() override;
    void PlayDeath(AACT_CharacterBase* Avatar, const FGameplayEventData& DeathData);

    bool bDeathPresented = false;

    UFUNCTION()
    void HandleMontageCompleted();

    UFUNCTION()
    void HandleMontageInterrupted();
};
