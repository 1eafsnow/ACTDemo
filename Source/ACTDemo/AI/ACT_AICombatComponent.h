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

    // Maximum change in the movement speed limit per second (cm/s²).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "1"))
    float SpeedUpRate = 700.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "1"))
    float SlowDownRate = 900.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "0"))
    float AttackRange = 180.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "0", ClampMax = "180"))
    float AttackAngle = 45.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "0"))
    float AttackIntervalMin = 1.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat", meta = (ClampMin = "0"))
    float AttackIntervalMax = 2.5f;

    // The built-in duel controller replaces the optional behavior tree when enabled.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Duel")
    bool bUseDuelTactics = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Duel", meta = (ClampMin = "0.1", Units = "s"))
    float ObservationTime = 1.6f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Duel", meta = (ClampMin = "0", Units = "s"))
    float ReactionDelay = 0.2f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Duel", meta = (ClampMin = "0", ClampMax = "1"))
    float GuardChance = 0.6f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Duel", meta = (ClampMin = "1", ClampMax = "1.8"))
    float CircleRangeScale = 1.3f;

    // Includes the opening strike. The weapon's combo graph may end sooner.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combo", meta = (ClampMin = "1", ClampMax = "12"))
    int32 MaxComboHits = 3;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combo", meta = (ClampMin = "0", ClampMax = "1"))
    float ComboContinueChance = 0.8f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combo", meta = (ClampMin = "0.1"))
    float ComboRangeScale = 1.2f;

    bool IsAttackReady() const;
    bool IsAttacking() const;
    bool IsInRange(const AActor* Target) const;
    bool TryAttack(AActor* Target);
    void UpdateCooldown();

private:
    bool bWaitingForAttackEnd = false;
    double NextAttackTime = 0.0;
};
