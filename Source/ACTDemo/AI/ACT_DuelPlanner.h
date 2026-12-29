#pragma once

// A single decision per perception update. Distances are relative to melee reach.
namespace ACTDuel
{
    enum class EAction : unsigned char
    {
        Watch,
        Circle,
        Retreat,
        Guard,
        Advance,
        Strike
    };

    struct FObservation
    {
        double Now;
        double ReachRatio;
        bool bReady;
        bool bThreat;
        bool bOpening;
        bool bDodging;
        bool bCanGuard;
        bool bBlocking;
        float ReactionDelay;
        float GuardChance;
        float Patience;
    };

    struct FPlanner
    {
        EAction Action = EAction::Watch;
        double Until = 0.0;
        double PressureAt = 0.0;
        double ReactAt = 0.0;
        double GuardReadyAt = 0.0;
        double CounterUntil = 0.0;
        bool bSawThreat = false;
        bool bResponded = false;
        bool bStarted = false;

        EAction Choose(EAction Next, double End)
        {
            Action = Next;
            Until = End;
            return Action;
        }

        void AfterAttack(double Now, float Patience)
        {
            bStarted = true;
            PressureAt = Now + Patience;
            CounterUntil = 0.0;
            Choose(EAction::Retreat, Now + 0.45);
        }

        EAction Decide(const FObservation& View, float Roll)
        {
            const double Now = View.Now;
            if (!bStarted)
            {
                bStarted = true;
                PressureAt = Now + View.Patience;
                Choose(EAction::Circle, Now + 0.55);
            }

            if (View.bThreat && !bSawThreat)
            {
                ReactAt = Now + View.ReactionDelay;
                bResponded = false;
            }
            if (!View.bThreat && bSawThreat && Now >= ReactAt)
            {
                CounterUntil = Now + 0.7;
            }
            bSawThreat = View.bThreat;

            if (Action == EAction::Guard && Now < Until && View.ReachRatio < 1.85)
            {
                return Action;
            }
            if (View.bThreat && !bResponded && Now >= ReactAt)
            {
                bResponded = true;
                if (View.bCanGuard && Now >= GuardReadyAt && Roll < View.GuardChance)
                {
                    GuardReadyAt = Now + 1.8;
                    return Choose(EAction::Guard, Now + 0.75);
                }
                return Choose(EAction::Retreat, Now + 0.45);
            }

            if (View.ReachRatio > 2.0)
            {
                return Choose(EAction::Advance, Now);
            }
            if (View.bDodging)
            {
                return Choose(EAction::Watch, Now + 0.15);
            }

            const bool bPunish = View.bOpening || Now < CounterUntil;
            const bool bPressure = Now >= PressureAt;
            if (View.bReady && !View.bThreat && (bPunish || bPressure))
            {
                return Choose(View.ReachRatio <= 1.0 ? EAction::Strike : EAction::Advance, Now);
            }
            if (Action != EAction::Guard && Now < Until)
            {
                return Action;
            }
            if (View.ReachRatio < 0.75)
            {
                return Choose(EAction::Retreat, Now + 0.4);
            }
            // Occasionally brace before an expected hit, even against fast attacks.
            if (!View.bThreat && !View.bBlocking && View.bCanGuard && View.ReachRatio <= 1.25
                && Now >= GuardReadyAt && Roll < View.GuardChance * 0.35f)
            {
                GuardReadyAt = Now + 1.8;
                return Choose(EAction::Guard, Now + 0.6);
            }
            if (View.bBlocking || Roll < 0.65f)
            {
                return Choose(EAction::Circle, Now + 0.85);
            }
            return Choose(EAction::Watch, Now + 0.45);
        }
    };
}
