#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "ACT_CombatTypes.generated.h"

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

UENUM(BlueprintType)
enum class EACT_DefenseResult : uint8
{
    None,
    Blocked,
    PerfectBlock
};

USTRUCT(BlueprintType)
struct FACT_DefenseResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Defense")
    EACT_DefenseResult Result = EACT_DefenseResult::None;

    UPROPERTY(BlueprintReadOnly, Category = "Defense")
    float FinalDamage = 0.0f;
};

enum class EACT_Action : uint8
{
    None,
    Attack,
    Dodge,
    Defend,
    Move
};
