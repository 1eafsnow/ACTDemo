#pragma once

#include "CoreMinimal.h"
#include "UI/ACT_StatusWidgetBase.h"
#include "ACT_EnemyStatusWidget.generated.h"

UCLASS()
class ACTDEMO_API UACT_EnemyStatusWidget : public UACT_StatusWidgetBase
{
    GENERATED_BODY()

public:
    void SetTargeted(bool bTargeted);

protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Status")
    void OnTargetedChanged(bool bTargeted);

private:
    bool bWasTargeted = false;
};
