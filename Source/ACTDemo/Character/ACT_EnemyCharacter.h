// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TimerManager.h"
#include "Character/ACT_CharacterBase.h"
#include "ACT_EnemyCharacter.generated.h"

/**
 * Base class for enemy characters.
 */
UCLASS()
class ACTDEMO_API AACT_EnemyCharacter : public AACT_CharacterBase
{
	GENERATED_BODY()

public:
    AACT_EnemyCharacter();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
    TObjectPtr<class UACT_AICombatComponent> AICombat;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
    TObjectPtr<class UWidgetComponent> StatusWidgetComponent;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(EditDefaultsOnly, Category = "UI", meta = (ClampMin = "0", Units = "cm"))
    float StatusMaxDistance = 2500.0f;

    UPROPERTY(EditDefaultsOnly, Category = "UI")
    bool bHideFullHealth = false;

private:
    void UpdateStatusVisibility();
    FTimerHandle StatusVisibilityTimer;
};
