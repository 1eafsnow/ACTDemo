// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Character.h"
#include "ACT_CharacterBase.generated.h"

class UACT_AbilitySystemComponent;
class UGameplayAbility;
class UACT_AttackComponent;
class UACT_ComboComponent;
class UACT_EquipmentComponent;
class UACT_AttributeSet;
class UACT_HitReactionComponent;

/**
 * Common base class for player and enemy characters.
 */
UCLASS()
class ACTDEMO_API AACT_CharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UACT_AttackComponent> AttackComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UACT_HitReactionComponent> HitReactionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UACT_ComboComponent> ComboComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment")
	TObjectPtr<UACT_EquipmentComponent> EquipmentComponent;

public:
	// Sets default values for this character's properties
	AACT_CharacterBase();

	UFUNCTION(BlueprintPure, Category = "Combat")
	UACT_AttackComponent* GetAttackComponent() const { return AttackComponent; }

	UFUNCTION(BlueprintPure, Category = "Character|Movement")
	FVector GetMoveIntent() const { return MoveIntent; }

	float GetAttackTurnSpeed() const { return AttackTurnSpeed; }

	UFUNCTION(BlueprintPure, Category = "Equipment")
	UACT_EquipmentComponent* GetEquipmentComponent() const;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	/**
	 * Applies movement input along a world-space direction.
	 *
	 * @param Direction Movement direction in world space.
	 * @param Scale Input magnitude.
	 */
	UFUNCTION(BlueprintCallable, Category = "Character|Movement")
	void MoveInWorldDirection(FVector Direction, float Scale = 1.0f);

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	/** Attempts to activate granted abilities matching the supplied tag. */
	UFUNCTION(BlueprintCallable, Category = "Abilities")
	bool TryActivateAbilityByTag(FGameplayTag AbilityTag);

	UFUNCTION(BlueprintCallable, Category = "Target Lock")
	void ToggleTargetLock();

	UFUNCTION(BlueprintCallable, Category = "Target Lock")
	void UnlockTarget();

	UFUNCTION(BlueprintPure, Category = "Target Lock")
	bool IsTargetLocked() const;

	UFUNCTION(BlueprintPure, Category = "Target Lock")
	AActor* GetLockTarget() const;

	/** Starts an attack ability or submits input to the active combo. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool RequestLightAttack(FGameplayTag AbilityTag, FGameplayTag InputTag);

	/** Stores the current movement input in world space. */
	void SetMoveIntent(const FVector& Direction);

	/** Returns whether the character currently has movement input. */
	UFUNCTION(BlueprintPure, Category = "Character|Movement")
	bool HasMoveIntent() const;

	/** Opens or closes the attack turning window. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Rotation")
	void SetAttackTurnWindow(bool bOpen);

	UFUNCTION(BlueprintPure, Category = "Combat|Rotation")
	bool IsAttackTurnWindowOpen() const;

protected:
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_Controller() override;

	/** Abilities granted once during character initialization. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Abilities")
	TArray<TSubclassOf<UGameplayAbility>> DefaultAbilities;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UACT_AbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Target Lock")
	FName LockTargetTag = TEXT("Enemy");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Target Lock", meta = (ClampMin = "0.0"))
	float LockSearchDistance = 1500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Target Lock", meta = (ClampMin = "0.0"))
	float LockBreakDistance = 2000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Target Lock", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float LockSearchHalfAngle = 60.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Target Lock", meta = (ClampMin = "0.0"))
	float LockCameraRotationSpeed = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Target Lock", meta = (ClampMin = "0.0"))
	float LockCharacterRotationSpeed = 3.0f;

	// Additional downward camera pitch while locked onto a target.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Target Lock|Camera", meta = (ClampMin = "0.0", ClampMax = "45.0"))
	float LockCameraDownPitch = 20.0f;

	// Controls how quickly the character turns during attack startup.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Rotation", meta = (ClampMin = "0.0"))
	float AttackTurnSpeed = 12.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UACT_AttributeSet> AttributeSet;

private:
	void InitializeAbilityActorInfo();
	void GrantDefaultAbilities();

	bool bDefaultAbilitiesGranted = false;

	AActor* FindLockTarget() const;
	void UpdateTargetLock(float DeltaTime);

	TWeakObjectPtr<AActor> LockTarget;
	bool bHadLockTarget = false;
	bool bPreviousOrientRotationToMovement = true;

	FVector MoveIntent = FVector::ZeroVector;
};
