// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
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
};
