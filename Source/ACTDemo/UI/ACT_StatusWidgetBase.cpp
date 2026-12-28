#include "UI/ACT_StatusWidgetBase.h"
#include "Ability/ACT_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Engine/World.h"
#include "TimerManager.h"

TSharedRef<SWidget> UACT_StatusWidgetBase::RebuildWidget()
{
    if (WidgetTree && !WidgetTree->RootWidget)
    {
        UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("StatusCanvas"));
        WidgetTree->RootWidget = Canvas;
        BuildBars(Canvas);
    }
    return Super::RebuildWidget();
}

void UACT_StatusWidgetBase::BuildBars(UCanvasPanel* Canvas)
{
    AddBar(Canvas, false, FVector2D(176, 8), 0.0f, FLinearColor(0.90f, 0.065f, 0.045f));
}

void UACT_StatusWidgetBase::AddBar(UCanvasPanel* Canvas, bool bStamina, FVector2D Size, float OffsetY, FLinearColor Color)
{
    const float AnchorY = ShowsStamina() ? 1.0f : 0.5f;
    auto MakeLayer = [&](FName Name, int32 Order, FVector2D Dimensions, FLinearColor Tint)
    {
        UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), Name);
        FProgressBarStyle Style;
        Style.SetBackgroundImage(FSlateColorBrush(FLinearColor::Transparent));
        Style.SetFillImage(FSlateColorBrush(FLinearColor::White));
        Bar->SetWidgetStyle(Style);
        Bar->SetFillColorAndOpacity(Tint);
        Bar->SetPercent(1.0f);
        UCanvasPanelSlot* Layer = Canvas->AddChildToCanvas(Bar);
        Layer->SetAnchors(FAnchors(0.5f, AnchorY));
        Layer->SetAlignment(FVector2D(0.5f, 0.5f));
        Layer->SetPosition(FVector2D(0, OffsetY));
        Layer->SetSize(Dimensions);
        Layer->SetZOrder(Order);
        return Bar;
    };

    MakeLayer(bStamina ? TEXT("StaminaTrack") : TEXT("HealthTrack"), 0, Size + FVector2D(4, 4), FLinearColor(0.012f, 0.014f, 0.018f, 0.90f));
    UProgressBar* Trail = MakeLayer(bStamina ? TEXT("StaminaDelayBar") : TEXT("HealthDelayBar"), 1, Size, FLinearColor(1.0f, 0.73f, 0.33f));
    UProgressBar* Current = MakeLayer(bStamina ? TEXT("StaminaBar") : TEXT("HealthBar"), 2, Size, Color);
    if (bStamina)
    {
        StaminaBar = Current;
        StaminaDelayBar = Trail;
    }
    else
    {
        HealthBar = Current;
        HealthDelayBar = Trail;
    }
}

void UACT_StatusWidgetBase::NativeConstruct()
{
    Super::NativeConstruct();
    bConstructed = true;
    Connect();
}

void UACT_StatusWidgetBase::NativeDestruct()
{
    bConstructed = false;
    Disconnect();
    Super::NativeDestruct();
}

void UACT_StatusWidgetBase::BindAbilitySystem(UAbilitySystemComponent* NewSource)
{
    if (Source.Get() != NewSource)
    {
        Disconnect();
    }
    Source = NewSource;
    if (bConstructed)
    {
        Connect();
    }
}

void UACT_StatusWidgetBase::UnbindAbilitySystem()
{
    BindAbilitySystem(nullptr);
}

void UACT_StatusWidgetBase::Connect()
{
    Disconnect();
    UAbilitySystemComponent* ASC = Source.Get();
    if (!ASC || !ASC->HasAttributeSetForAttribute(UACT_AttributeSet::GetHealthAttribute()))
    {
        SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    auto Listen = [this, ASC](const FGameplayAttribute& Attribute)
    {
        ASC->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(this, &UACT_StatusWidgetBase::AttributeChanged);
    };
    Listen(UACT_AttributeSet::GetHealthAttribute());
    Listen(UACT_AttributeSet::GetMaxHealthAttribute());
    if (ShowsStamina())
    {
        Listen(UACT_AttributeSet::GetStaminaAttribute());
        Listen(UACT_AttributeSet::GetMaxStaminaAttribute());
    }
    Refresh(true);
}

void UACT_StatusWidgetBase::Disconnect()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(TrailTimer);
    }
    if (UAbilitySystemComponent* ASC = Source.Get())
    {
        ASC->GetGameplayAttributeValueChangeDelegate(UACT_AttributeSet::GetHealthAttribute()).RemoveAll(this);
        ASC->GetGameplayAttributeValueChangeDelegate(UACT_AttributeSet::GetMaxHealthAttribute()).RemoveAll(this);
        if (ShowsStamina())
        {
            ASC->GetGameplayAttributeValueChangeDelegate(UACT_AttributeSet::GetStaminaAttribute()).RemoveAll(this);
            ASC->GetGameplayAttributeValueChangeDelegate(UACT_AttributeSet::GetMaxStaminaAttribute()).RemoveAll(this);
        }
    }
}

void UACT_StatusWidgetBase::AttributeChanged(const FOnAttributeChangeData& Change)
{
    Refresh(false);
}

void UACT_StatusWidgetBase::Refresh(bool bSnap)
{
    UAbilitySystemComponent* ASC = Source.Get();
    if (!ASC || !GetWorld())
    {
        return;
    }
    const double Now = GetWorld()->GetTimeSeconds();
    const float Health = ASC->GetNumericAttribute(UACT_AttributeSet::GetHealthAttribute());
    HealthTrail.Set(Health, ASC->GetNumericAttribute(UACT_AttributeSet::GetMaxHealthAttribute()), Now, DelaySeconds, bSnap);
    if (HealthBar)
    {
        HealthBar->SetPercent(HealthTrail.Target);
    }
    if (ShowsStamina())
    {
        StaminaTrail.Set(ASC->GetNumericAttribute(UACT_AttributeSet::GetStaminaAttribute()),
            ASC->GetNumericAttribute(UACT_AttributeSet::GetMaxStaminaAttribute()), Now, DelaySeconds, bSnap);
        if (StaminaBar)
        {
            StaminaBar->SetPercent(StaminaTrail.Target);
        }
    }
    SetVisibility(ShowsStamina() || Health > 0.0f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    UpdateTrails();
}

void UACT_StatusWidgetBase::UpdateTrails()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }
    const double Now = World->GetTimeSeconds();
    const bool bHealthMoving = HealthTrail.Advance(Now, DrainSeconds);
    const bool bStaminaMoving = StaminaTrail.Advance(Now, DrainSeconds);
    if (HealthDelayBar)
    {
        HealthDelayBar->SetPercent(HealthTrail.Visible);
    }
    if (StaminaDelayBar)
    {
        StaminaDelayBar->SetPercent(StaminaTrail.Visible);
    }

    FTimerManager& Timers = World->GetTimerManager();
    if (!Source.IsValid() || !((HealthDelayBar && bHealthMoving) || (StaminaDelayBar && bStaminaMoving)))
    {
        Timers.ClearTimer(TrailTimer);
    }
    else if (!Timers.IsTimerActive(TrailTimer))
    {
        Timers.SetTimer(TrailTimer, this, &UACT_StatusWidgetBase::UpdateTrails, 1.0f / 60.0f, true);
    }
}
