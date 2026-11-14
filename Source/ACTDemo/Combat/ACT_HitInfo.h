#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "ACT_HitInfo.generated.h"

class AACT_Weapon;

/**
 * Information passed from a weapon to a hit target.
 */
USTRUCT(BlueprintType)
struct FACT_HitInfo
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Hit")
    TObjectPtr<AActor> Attacker = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "Hit")
    TObjectPtr<AACT_Weapon> Weapon = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "Hit")
    FHitResult HitResult;

    UPROPERTY(BlueprintReadOnly, Category = "Hit")
    float Damage = 0.0f;
};
