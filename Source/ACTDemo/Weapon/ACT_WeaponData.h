// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ACT_WeaponData.generated.h"

class AACT_Weapon;
class UACT_ComboData;
class UAnimInstance;
class UStaticMesh;
class UAnimMontage;
class UPoseSearchDatabase;

/**
 * Configuration shared by weapons of the same definition.
 */
UCLASS(BlueprintType)
class ACTDEMO_API UACT_WeaponData : public UDataAsset
{
	GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Locomotion")
    TObjectPtr<UPoseSearchDatabase> WalkDatabase;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Locomotion")
    TObjectPtr<UPoseSearchDatabase> RunDatabase;

    // Horizontal speed in cm/s. Separate thresholds prevent rapid gait changes.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Locomotion", meta = (ClampMin = "1.0"))
    float RunEnterSpeed = 300.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Locomotion", meta = (ClampMin = "0.0"))
    float RunExitSpeed = 260.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Defense")
    bool bCanDefend = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Defense", meta = (ClampMin = "0", ClampMax = "180"))
    float DefenseHalfAngle = 60.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Defense", meta = (ClampMin = "0", ClampMax = "1"))
    float DamageReduction = 0.8f;

    // The AnimGraph searches this database while guarding.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Defense")
    TObjectPtr<UPoseSearchDatabase> DefenseDatabase;

    // Optional one-shot transitions. Neither montage should loop.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Defense")
    TObjectPtr<UAnimMontage> DefendStartMontage;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Defense")
    TObjectPtr<UAnimMontage> DefendEndMontage;

    // May share the upper-body slot with DefendStartMontage.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Defense")
    TObjectPtr<UAnimMontage> BlockReactMontage;

    // Measured from the physical press, not from a buffered ability activation.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Perfect Defense", meta = (ClampMin = "0", Units = "s"))
    float PerfectBlockWindow = 0.4f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Perfect Defense")
    TObjectPtr<UAnimMontage> PerfectBlockMontage;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Perfect Defense", meta = (ClampMin = "0", Units = "cm"))
    float ParryPushDistance = 85.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Perfect Defense", meta = (ClampMin = "0.01", Units = "s"))
    float ParryPushDuration = 0.16f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Perfect Defense", meta = (ClampMin = "0.05", Units = "s"))
    float ParryStaggerDuration = 0.8f;

    // Actor class spawned when this weapon is equipped.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
    TSubclassOf<AACT_Weapon> WeaponActorClass;

    // Weapon mesh attached to the character.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
    TObjectPtr<UStaticMesh> WeaponMesh;

    // Socket on the character mesh used to attach the weapon.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
    FName AttachSocket = NAME_None;

    // Local transform applied after attaching the weapon.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
    FTransform AttachOffset = FTransform::Identity;

    // Base attack power used by the future damage system.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Attributes", meta = (ClampMin = "0.0"))
    float AttackPower = 10.0f;

    // Multiplier applied to attack-node stamina costs by the future stamina system.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Attributes", meta = (ClampMin = "0.0"))
    float StaminaCostMultiplier = 1.0f;

    // Combo configuration used while this weapon is equipped.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Combat")
    TObjectPtr<UACT_ComboData> ComboData;

    // Optional animation blueprint used while this weapon is equipped.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
    TSubclassOf<UAnimInstance> AnimationClass;
	
};
