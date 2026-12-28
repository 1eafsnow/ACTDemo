// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Ability/ACT_GameplayAbilityBase.h"
#include "ACT_GameplayAbility_Dodge.generated.h"

class UAnimMontage;

UENUM(BlueprintType)
enum class EACT_DodgeDirection : uint8
{
    Forward, ForwardRight, Right, BackRight, Backward, BackLeft, Left, ForwardLeft
};

UCLASS()
class ACTDEMO_API UACT_GameplayAbility_Dodge : public UACT_GameplayAbilityBase
{
    GENERATED_BODY()

public:
    UACT_GameplayAbility_Dodge();

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dodge")
    TMap<EACT_DodgeDirection, TObjectPtr<UAnimMontage>> DodgeMontages;

    virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
    UFUNCTION()
    void HandleWindow(FGameplayEventData Payload);

    UFUNCTION()
    void CompleteDodge();

    UFUNCTION()
    void InterruptDodge();

    UFUNCTION()
    void HandleRecoveryInput(FGameplayEventData Payload);

    void HandleActionActivated(UGameplayAbility* Action);
    FDelegateHandle ActionActivatedHandle;
    bool bInRecovery = false;

    void SetInvincible(bool bEnabled);
    bool bOwnsInvincibility = false;
    bool bEndingDodge = false;
};
