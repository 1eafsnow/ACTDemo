#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "AI/ACT_DuelPlanner.h"
#include "ACT_AIController.generated.h"

UCLASS()
class ACTDEMO_API AACT_AIController : public AAIController
{
    GENERATED_BODY()

public:
    AACT_AIController();
    virtual void Tick(float DeltaSeconds) override;
    bool TryAttackTarget();

protected:
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;

private:
    void UpdateCombat();
    void HandleComboWindow(int32 ConfirmedHits);
    void BindComboDecision(APawn* Unit);
    TWeakObjectPtr<class UACT_AttackComponent> ComboSource;
    TWeakObjectPtr<APawn> ComboTarget;
    void UpdateDuel(class AACT_CharacterBase* Fighter, AACT_CharacterBase* Opponent, double Now);
    void ResetDuel();
    void ReleaseGuard();
    void MoveInDuel(const FVector& Destination, double Now);

    ACTDuel::FPlanner Duel;
    TWeakObjectPtr<APawn> DuelTarget;
    double NextMoveTime = 0.0;
    double NextSideChange = 0.0;
    float DesiredMoveSpeed = 0.0f;
    bool bPreviousPathAcceleration = false;
    float CircleSide = 1.0f;
    bool bGuarding = false;
    bool bFinishingAttack = false;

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
