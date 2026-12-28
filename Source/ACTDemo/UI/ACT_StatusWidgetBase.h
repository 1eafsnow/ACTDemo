#pragma once

#include "CoreMinimal.h"
#include "TimerManager.h"
#include "Blueprint/UserWidget.h"
#include "UI/ACT_StatusTrail.h"
#include "ACT_StatusWidgetBase.generated.h"

class UAbilitySystemComponent;
class UCanvasPanel;
class UProgressBar;
struct FOnAttributeChangeData;

UCLASS(Abstract)
class ACTDEMO_API UACT_StatusWidgetBase : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Status")
    void BindAbilitySystem(UAbilitySystemComponent* NewSource);

    UFUNCTION(BlueprintCallable, Category = "Status")
    void UnbindAbilitySystem();

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void BuildBars(UCanvasPanel* Canvas);
    virtual bool ShowsStamina() const { return false; }

    void AddBar(UCanvasPanel* Canvas, bool bStamina, FVector2D Size, float OffsetY, FLinearColor Color);

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> HealthBar;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> HealthDelayBar;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> StaminaBar;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UProgressBar> StaminaDelayBar;

    UPROPERTY(EditDefaultsOnly, Category = "Status", meta = (ClampMin = "0.0"))
    float DelaySeconds = 0.2f;

    UPROPERTY(EditDefaultsOnly, Category = "Status", meta = (ClampMin = "0.0"))
    float DrainSeconds = 0.3f;

private:
    void Connect();
    void Disconnect();
    void AttributeChanged(const FOnAttributeChangeData& Change);
    void Refresh(bool bSnap);
    void UpdateTrails();

    TWeakObjectPtr<UAbilitySystemComponent> Source;
    FACT_StatusTrail HealthTrail;
    FACT_StatusTrail StaminaTrail;
    FTimerHandle TrailTimer;
    bool bConstructed = false;
};
