#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Combat/ACT_CombatTypes.h"
#include "ACT_CombatStateComponent.generated.h"

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTDEMO_API UACT_CombatStateComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UACT_CombatStateComponent();

    void BeginAction(EACT_Action Action);
    void EndAction(EACT_Action Action);
    bool ApplyWindow(FGameplayTag Event);
    void OpenRecovery();
    bool Allows(EACT_Action Target) const;

    bool CanAttack() const { return Allows(EACT_Action::Attack); }
    bool CanDefend() const { return Allows(EACT_Action::Defend); }
    bool CanDodge() const { return Allows(EACT_Action::Dodge); }
    bool CanMove() const;
    bool CanRotate() const;
    bool CanReceiveHit() const;
    bool IsLocked() const;
    void BeginStagger(FVector Displacement, float PushSeconds, float Duration);
    void EndStagger(bool bResumeInput);

protected:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    // Identifies the owner of this cancel window. GAS owns hard locks.
    EACT_Action Source = EACT_Action::None;
    uint8 ExplicitMask = 0;
    uint8 OpenMask = 0;
    bool bRecovery = false;

    bool bStaggered = false;
    FVector PushOffset = FVector::ZeroVector;
    float PushDuration = 0.0f;
    float StaggerDuration = 0.0f;
    float StaggerElapsed = 0.0f;
    TWeakObjectPtr<class UBrainComponent> PausedBrain;
};
