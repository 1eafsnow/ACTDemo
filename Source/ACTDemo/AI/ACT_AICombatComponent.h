#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ACT_AICombatComponent.generated.h"

UCLASS(ClassGroup = (AI), meta = (BlueprintSpawnableComponent))
class ACTDEMO_API UACT_AICombatComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
    TObjectPtr<class UBehaviorTree> BehaviorTree;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Sight", meta = (ClampMin = "0"))
    float SightRadius = 2000.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Sight", meta = (ClampMin = "0"))
    float LoseSightRadius = 2500.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Sight", meta = (ClampMin = "0", ClampMax = "180"))
    float PeripheralVisionAngle = 75.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Sight", meta = (ClampMin = "0"))
    float TargetMemoryTime = 5.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "0"))
    float MaxChaseDistance = 4000.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "0"))
    float ChaseSpeed = 500.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "0"))
    float CombatMoveSpeed = 250.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "0"))
    float AttackRange = 180.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "0", ClampMax = "180"))
    float AttackAngle = 45.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "0"))
    float AttackIntervalMin = 1.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "0"))
    float AttackIntervalMax = 2.5f;

    bool IsAttacking() const;
    bool IsInRange(const AActor* Target) const;
    bool TryAttack(AActor* Target);
    void UpdateCooldown();

private:
    bool bWaitingForAttackEnd = false;
    double NextAttackTime = 0.0;
};
