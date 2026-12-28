#include "UI/ACT_PlayerStatusWidget.h"

void UACT_PlayerStatusWidget::BuildBars(UCanvasPanel* Canvas)
{
    AddBar(Canvas, false, FVector2D(500, 16), -102.0f, FLinearColor(0.84f, 0.055f, 0.044f));
    AddBar(Canvas, true, FVector2D(500, 8), -84.0f, FLinearColor(0.09f, 0.75f, 0.36f));
}
