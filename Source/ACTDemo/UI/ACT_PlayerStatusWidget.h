#pragma once

#include "CoreMinimal.h"
#include "UI/ACT_StatusWidgetBase.h"
#include "ACT_PlayerStatusWidget.generated.h"

UCLASS()
class ACTDEMO_API UACT_PlayerStatusWidget : public UACT_StatusWidgetBase
{
    GENERATED_BODY()

protected:
    virtual bool ShowsStamina() const override { return true; }
    virtual void BuildBars(UCanvasPanel* Canvas) override;
};
