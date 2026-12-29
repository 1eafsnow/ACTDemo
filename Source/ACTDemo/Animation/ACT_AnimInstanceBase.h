// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimNodeReference.h"
#include "ACT_AnimInstanceBase.generated.h"

class UPoseSearchDatabase;

/**
 * Common animation data for player and enemy characters.
 */
UCLASS()
class ACTDEMO_API UACT_AnimInstanceBase : public UAnimInstance
{
	GENERATED_BODY()
	
public:
    virtual void NativeUninitializeAnimation() override;
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;

    // Existing On Update binding handles all weapon gaits. Return value still indicates defense.
    UFUNCTION(BlueprintCallable, Category = "Animation|Defense", meta = (BlueprintThreadSafe))
    bool UpdateDefenseLocomotion(const FAnimNodeReference& Node);

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation|Defense")
    bool bUseDefenseLocomotion = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation|Defense")
    bool bIsDefending = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation|Defense")
    TObjectPtr<UPoseSearchDatabase> DefenseDatabase;

    UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Animation|Movement")
    TObjectPtr<UPoseSearchDatabase> ActiveLocomotionDatabase;

    // Horizontal movement speed in centimeters per second.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation|Movement")
    float GroundSpeed = 0.0f;

    // Whether the character is falling or jumping.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation|Movement")
    bool bIsInAir = false;

    // Whether the movement component currently has acceleration.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation|Movement")
    bool bHasAcceleration = false;

private:
    void SetGuardSourceUpdates(bool bEnabled);

    float EnemySlowTime = 0.0f;
    bool bTraceEnemyGait = false;
    bool bUpdatingGuardSource = false;
    TArray<FName> OverriddenGuardSlots;
};
