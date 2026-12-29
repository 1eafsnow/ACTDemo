#include <cassert>
#include <cstdio>
#include "../../Source/ACTDemo/AI/ACT_DuelPlanner.h"
using namespace ACTDuel;
int main()
{
    FObservation v{0, 0.95, true, false, false, false, true, false, 0.2f, 0.6f, 1.6f};
    FPlanner p;
    assert(p.Decide(v, 0.4f) == EAction::Circle);
    v.Now = 0.1;
    v.bThreat = true;
    assert(p.Decide(v, 0.1f) != EAction::Guard);
    v.Now = 0.31;
    assert(p.Decide(v, 0.1f) == EAction::Guard);
    v.Now = 0.6;
    v.bThreat = false;
    assert(p.Decide(v, 0.5f) == EAction::Guard);
    v.Now = 1.1;
    assert(p.Decide(v, 0.7f) == EAction::Strike);
    p.AfterAttack(v.Now, 1.6f);
    v.bReady = false;
    assert(p.Decide(v, 0.5f) == EAction::Retreat);
    v.Now = 3.0;
    assert(p.Decide(v, 0.9f) != EAction::Strike);
    v.bReady = true;
    v.bDodging = true;
    assert(p.Decide(v, 0.9f) == EAction::Watch);
    v.bDodging = false;
    v.ReachRatio = 1.5;
    assert(p.Decide(v, 0.9f) == EAction::Advance);
    v.ReachRatio = 0.95;
    assert(p.Decide(v, 0.9f) == EAction::Strike);
    v.bCanGuard = false;
    v.bThreat = true;
    p.Decide(v, 0.0f);
    v.Now += 0.3;
    assert(p.Decide(v, 0.0f) == EAction::Retreat);
    int attacks = 0;
    for (int i = 0; i < 10000; ++i)
    {
        v.Now += 0.1;
        v.bThreat = i % 35 < 7;
        v.bReady = i % 20 < 12;
        v.bDodging = i % 45 < 5;
        v.bCanGuard = i % 75 < 42;
        v.ReachRatio = (i % 25) * 0.1;
        const auto action = p.Decide(v, (i % 13) / 13.0f);
        if (action == EAction::Strike)
        {
            assert(v.bReady && !v.bThreat && !v.bDodging && v.ReachRatio <= 1.0);
            ++attacks;
            p.AfterAttack(v.Now, 1.6f);
        }
    }
    assert(attacks > 0);
    printf("PASS: %d strikes in 10000 observations\n", attacks);
}
