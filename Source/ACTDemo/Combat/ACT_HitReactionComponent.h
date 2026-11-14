#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/ACT_HitInfo.h"
#include "ACT_HitReactionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACT_OnHitReceived, const FACT_HitInfo&, HitInfo);

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTDEMO_API UACT_HitReactionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UACT_HitReactionComponent();

    // Returns true when the hit was accepted and its damage was applied.
    bool ReceiveHit(const FACT_HitInfo& HitInfo);

    UPROPERTY(BlueprintAssignable, Category = "Combat|Hit")
    FACT_OnHitReceived OnHitReceived;
};
