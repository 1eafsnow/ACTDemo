#include "UI/ACT_EnemyStatusWidget.h"

void UACT_EnemyStatusWidget::SetTargeted(bool bTargeted)
{
    if (bWasTargeted != bTargeted)
    {
        bWasTargeted = bTargeted;
        OnTargetedChanged(bTargeted);
    }
}
