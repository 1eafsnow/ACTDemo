#pragma once

#include "CoreMinimal.h"

// Percentages are normalized. A second hit restarts the hold at the visible value.
struct FACT_StatusTrail
{
    float Target = 0.0f;
    float Visible = 0.0f;
    float Start = 0.0f;
    double Begin = 0.0;

    void Set(float Value, float Maximum, double Now, float Hold, bool bSnap)
    {
        const float Next = Maximum > 0.0f ? FMath::Clamp(Value / Maximum, 0.0f, 1.0f) : 0.0f;
        if (bSnap || Next > Target)
        {
            Visible = Next;
        }
        else if (Next < Target)
        {
            Start = Visible;
            Begin = Now + Hold;
        }
        Target = Next;
    }

    bool Advance(double Now, float Duration)
    {
        if (Visible > Target && Now >= Begin)
        {
            const float Alpha = Duration > 0.0f ? FMath::Clamp(float(Now - Begin) / Duration, 0.0f, 1.0f) : 1.0f;
            Visible = Alpha >= 1.0f ? Target : FMath::Lerp(Start, Target, Alpha);
        }
        return Visible > Target;
    }
};
