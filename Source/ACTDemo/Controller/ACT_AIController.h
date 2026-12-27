#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "ACT_AIController.generated.h"

UCLASS()
class ACTDEMO_API AACT_AIController : public AAIController
{
    GENERATED_BODY()

public:
    AACT_AIController();
    bool TryAttackTarget();

protected:
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;

private:
    void UpdateCombat();

    UPROPERTY()
    TObjectPtr<class UAISenseConfig_Sight> Sight;

    UPROPERTY()
    TObjectPtr<class UACT_AICombatComponent> Combat;

    TWeakObjectPtr<APawn> Target;
    FVector MoveGoal = FVector::ZeroVector;
    FVector Home = FVector::ZeroVector;
    FVector LastSeen = FVector::ZeroVector;
    double LastSeenTime = 0.0;
    FTimerHandle UpdateTimer;
    bool bUsingTree = false;
    bool bVisible = false;
    bool bReturning = false;
};
