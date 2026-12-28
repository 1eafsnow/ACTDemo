#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "ACT_ActionTransitionComponent.generated.h"

enum class EACT_Action : uint8
{
    None,
    Attack,
    Dodge,
    Defend,
    Move
};

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTDEMO_API UACT_ActionTransitionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UACT_ActionTransitionComponent();

    void BeginAction(EACT_Action Action);
    void EndAction(EACT_Action Action);
    bool ApplyWindow(FGameplayTag Event);
    void OpenRecovery();
    bool Allows(EACT_Action Target) const;

private:
    EACT_Action Source = EACT_Action::None;
    uint8 ExplicitMask = 0;
    uint8 OpenMask = 0;
    bool bRecovery = false;
};
