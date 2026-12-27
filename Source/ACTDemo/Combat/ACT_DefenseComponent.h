#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/ACT_HitInfo.h"
#include "ACT_DefenseComponent.generated.h"

class UACT_WeaponData;

UENUM(BlueprintType)
enum class EACT_DefenseResult : uint8
{
    None,
    Blocked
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

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTDEMO_API UACT_DefenseComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UACT_DefenseComponent();
    bool bDefendHeld = false;
    UACT_WeaponData* GetGuardWeapon() const;
    FACT_DefenseResult EvaluateDefense(const FACT_HitInfo& Hit) const;

    UPROPERTY(EditDefaultsOnly, Category = "Defense", meta = (ClampMin = "0", Units = "cm/s"))
    float DefenseMoveSpeed = 150.0f;
};
