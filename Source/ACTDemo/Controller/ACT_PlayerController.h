// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "ACT_PlayerController.generated.h"

class UACT_PlayerStatusWidget;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * Handles player movement and camera input.
 */
UCLASS()
class ACTDEMO_API AACT_PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
    virtual void SetPawn(APawn* InPawn) override;

protected:
    UPROPERTY(EditDefaultsOnly, Category = "UI")
    TSubclassOf<UACT_PlayerStatusWidget> PlayerStatusWidgetClass;

    virtual void BeginPlay() override;

    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    virtual void OnUnPossess() override;
    virtual void SetupInputComponent() override;

    // Asset tag used to find the granted light attack ability.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    FGameplayTag LightAttackAbilityTag;
    // Input tag submitted to the active combo.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    FGameplayTag LightAttackInputTag;

    // Input mapping context added for the local player.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> InputMappingContext;

    // Axis2D action: X is right/left, Y is forward/backward.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> MoveAction;
    // Axis2D action: X controls yaw, Y controls pitch.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> LookAction;
    // Input action used for light attacks.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> LightAttackAction;
    // Input action used to toggle target lock.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> TargetLockAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> DodgeAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input", meta = (Categories = "Ability"))
    FGameplayTag DodgeAbilityTag;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> DefendAction;

private:
    void RefreshStatusWidget();

    UPROPERTY(Transient)
    TObjectPtr<UACT_PlayerStatusWidget> PlayerStatusWidget;

    bool bStatusReady = false;

    void StartDefend();
    void ReleaseDefend();
    TWeakObjectPtr<class AACT_CharacterBase> DefenseInputOwner;
    void Dodge();
    void ReleaseDodge();
    void Move(const FInputActionValue& Value);
    void StopMove();
    void Look(const FInputActionValue& Value);
    void LightAttack();
    void ToggleTargetLock();
	
};
