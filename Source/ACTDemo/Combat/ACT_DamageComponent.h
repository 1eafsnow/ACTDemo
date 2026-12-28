#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/ACT_CombatTypes.h"
#include "ACT_DamageComponent.generated.h"

class UACT_WeaponData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACT_OnHitReceived, const FACT_HitInfo&, HitInfo);

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTDEMO_API UACT_DamageComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UACT_DamageComponent();

    UACT_WeaponData* GetGuardWeapon() const;
    FACT_DefenseResult EvaluateDefense(const FACT_HitInfo& Hit) const;

    UPROPERTY(EditDefaultsOnly, Category = "Defense", meta = (ClampMin = "0", Units = "cm/s"))
    float DefenseMoveSpeed = 150.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Debug")
    bool bInfiniteHealth = false;

    // Returns true when the hit was accepted and its damage was applied.
    bool ReceiveHit(const FACT_HitInfo& HitInfo);

    UPROPERTY(BlueprintAssignable, Category = "Combat|Hit")
    FACT_OnHitReceived OnHitReceived;
};
