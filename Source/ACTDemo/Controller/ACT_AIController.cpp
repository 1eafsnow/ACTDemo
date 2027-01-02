#include "Controller/ACT_AIController.h"
#include "Combat/ACT_CombatStateComponent.h"
#include "Combat/ACT_DamageComponent.h"
#include "Combat/ACT_AttackComponent.h"
#include "Combat/ACT_GameplayTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Character/ACT_CharacterBase.h"
#include "AI/ACT_AICombatComponent.h"
#include "Ability/ACT_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Sight.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"

static bool IsLivingCombatant(const APawn* Pawn)
{
    const AACT_CharacterBase* Unit = Cast<AACT_CharacterBase>(Pawn);
    const UAbilitySystemComponent* ASC = IsValid(Unit) ? Unit->GetAbilitySystemComponent() : nullptr;
    return ASC && ASC->GetNumericAttribute(UACT_AttributeSet::GetHealthAttribute()) > 0.0f;
}

AACT_AIController::AACT_AIController()
{
    PrimaryActorTick.bCanEverTick = true;
    SetPerceptionComponent(*CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("EnemyPerception")));
    Sight = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("EnemySight"));
    Sight->DetectionByAffiliation.bDetectEnemies = true;
    Sight->DetectionByAffiliation.bDetectFriendlies = true;
    Sight->DetectionByAffiliation.bDetectNeutrals = true;
}

void AACT_AIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    Combat = InPawn->FindComponentByClass<UACT_AICombatComponent>();
    if (!Combat)
    {
        return;
    }

    BindComboDecision(InPawn);

    DesiredMoveSpeed = Combat->CombatMoveSpeed;
    if (ACharacter* Unit = GetCharacter())
    {
        UCharacterMovementComponent* Movement = Unit->GetCharacterMovement();
        if (FNavMovementProperties* NavProps = Movement->GetNavMovementProperties())
        {
            bPreviousPathAcceleration = NavProps->bUseAccelerationForPaths;
            NavProps->bUseAccelerationForPaths = true;
        }
    }

    Home = LastSeen = InPawn->GetActorLocation();
    Sight->SightRadius = Combat->SightRadius;
    Sight->LoseSightRadius = FMath::Max(Combat->SightRadius, Combat->LoseSightRadius);
    Sight->PeripheralVisionAngleDegrees = Combat->PeripheralVisionAngle;
    GetPerceptionComponent()->ConfigureSense(*Sight);
    GetPerceptionComponent()->RequestStimuliListenerUpdate();

    if (!Combat->bUseDuelTactics && Combat->BehaviorTree && Combat->BehaviorTree->BlackboardAsset)
    {
        UBlackboardComponent* Board = nullptr;
        if (UseBlackboard(Combat->BehaviorTree->BlackboardAsset, Board))
        {
            Board->SetValueAsVector(TEXT("HomeLocation"), Home);
            Board->SetValueAsFloat(TEXT("AttackRange"), Combat->AttackRange);
            bUsingTree = RunBehaviorTree(Combat->BehaviorTree);
        }
    }
    GetWorldTimerManager().SetTimer(UpdateTimer, this, &AACT_AIController::UpdateCombat, 0.1f, true);
}

void AACT_AIController::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    AACT_CharacterBase* Fighter = Cast<AACT_CharacterBase>(GetPawn());
    if (!Combat || !Fighter || !GetWorldTimerManager().IsTimerActive(UpdateTimer))
    {
        return;
    }

    // Guard owns its speed cap. Never overwrite ability movement or stagger locks.
    UCharacterMovementComponent* Movement = Fighter->GetCharacterMovement();
    if (bGuarding || !Fighter->GetCombatState()->CanMove()
        || Fighter->GetAbilitySystemComponent()->HasMatchingGameplayTag(ACTTags::State_Defending))
    {
        return;
    }

    const float CurrentSpeedLimit = Movement->MaxWalkSpeed;
    const float Rate = DesiredMoveSpeed > CurrentSpeedLimit ? Combat->SpeedUpRate : Combat->SlowDownRate;
    Movement->MaxWalkSpeed = FMath::FInterpConstantTo(CurrentSpeedLimit, DesiredMoveSpeed, DeltaSeconds, FMath::Max(1.0f, Rate));
}

void AACT_AIController::OnUnPossess()
{
    GetWorldTimerManager().ClearTimer(UpdateTimer);
    ClearFocus(EAIFocusPriority::Gameplay);
    ResetDuel();
    if (Combat && GetCharacter())
    {
        if (FNavMovementProperties* NavProps = GetCharacter()->GetCharacterMovement()->GetNavMovementProperties())
        {
            NavProps->bUseAccelerationForPaths = bPreviousPathAcceleration;
        }
    }
    BindComboDecision(nullptr);
    ComboTarget.Reset();
    Target.Reset();
    Combat = nullptr;
    bVisible = bReturning = bUsingTree = false;
    Super::OnUnPossess();
}

void AACT_AIController::BindComboDecision(APawn* Unit)
{
    AACT_CharacterBase* Fighter = Cast<AACT_CharacterBase>(Unit);
    UACT_AttackComponent* Attack = Fighter ? Fighter->GetAttackComponent() : nullptr;
    if (ComboSource.Get() == Attack && (!Attack || Attack->OnComboDecision.IsBoundToObject(this)))
    {
        return;
    }
    if (ComboSource.IsValid())
    {
        ComboSource->OnComboDecision.RemoveAll(this);
    }
    ComboSource = Attack;
    if (Attack)
    {
        Attack->OnComboDecision.AddUObject(this, &AACT_AIController::HandleComboWindow);
    }
}

bool AACT_AIController::TryAttackTarget()
{
    if (!Combat || !bVisible || !IsLivingCombatant(GetPawn()) || !IsLivingCombatant(Target.Get()) || !Combat->IsInRange(Target.Get()) || !LineOfSightTo(Target.Get()))
    {
        return false;
    }
    if (GetMoveStatus() != EPathFollowingStatus::Idle)
    {
        StopMovement();
    }
    BindComboDecision(GetPawn());
    const TWeakObjectPtr<APawn> PreviousTarget = ComboTarget;
    ComboTarget = Target;
    if (!Combat->TryAttack(Target.Get()))
    {
        ComboTarget = PreviousTarget;
        return false;
    }
    return true;
}

void AACT_AIController::HandleComboWindow(int32 ConfirmedHits)
{
    AACT_CharacterBase* Fighter = Cast<AACT_CharacterBase>(GetPawn());
    AACT_CharacterBase* Opponent = Cast<AACT_CharacterBase>(ComboTarget.Get());
    if (!Combat || !IsLivingCombatant(Fighter) || !IsLivingCombatant(Opponent)
        || !Opponent->IsPlayerControlled() || Fighter->GetCombatState()->IsLocked()
        || (Target.IsValid() && Opponent != Target.Get()))
    {
        UE_LOG(LogTemp, Display, TEXT("[AICombo] hit=%d interrupted or target lost"), ConfirmedHits);
        return;
    }

    UACT_AttackComponent* Attack = Fighter->GetAttackComponent();
    const float Distance = Fighter->GetDistanceTo(Opponent);
    const FVector Direction = (Opponent->GetActorLocation() - Fighter->GetActorLocation()).GetSafeNormal2D();
    const float Limit = Combat->AttackRange * Combat->ComboRangeScale;
    const TCHAR* Result = TEXT("accepted");
    if (ConfirmedHits >= Combat->MaxComboHits)
    {
        Result = TEXT("hit limit");
    }
    else if (Distance > Limit || FVector::DotProduct(Fighter->GetActorForwardVector(), Direction) < 0.0)
    {
        Result = TEXT("out of reach or behind");
    }
    else if (Opponent->GetAbilitySystemComponent()->HasMatchingGameplayTag(ACTTags::State_Dodging) || !LineOfSightTo(Opponent))
    {
        Result = TEXT("dodging or occluded");
    }
    else if (Combat->ComboContinueChance < 1.0f && FMath::FRand() >= Combat->ComboContinueChance)
    {
        Result = TEXT("chance");
    }
    else if (!Attack->QueueDirectedFollowUp(ACTTags::Input_Attack_Light, Direction))
    {
        Result = TEXT("no valid light transition or montage");
    }

    UE_LOG(LogTemp, Display, TEXT("[AICombo] %s node=%s hit=%d distance=%.0f limit=%.0f result=%s"),
        *GetNameSafe(Fighter), *Attack->GetCurrentNodeId().ToString(), ConfirmedHits, Distance, Limit, Result);
}

void AACT_AIController::UpdateCombat()
{
    ACharacter* Unit = GetCharacter();
    if (!Combat || !IsLivingCombatant(Unit))
    {
        ResetDuel();
        GetWorldTimerManager().ClearTimer(UpdateTimer);
        StopMovement();
        ClearFocus(EAIFocusPriority::Gameplay);
        if (GetBrainComponent())
        {
            GetBrainComponent()->StopLogic(TEXT("Enemy inactive"));
        }
        return;
    }

    AACT_CharacterBase* Fighter = Cast<AACT_CharacterBase>(Unit);
    if (Fighter && Fighter->GetCombatState()->IsLocked())
    {
        ResetDuel();
        StopMovement();
        return;
    }
    Combat->UpdateCooldown();
    if (!Combat->IsAttacking())
    {
        ComboTarget.Reset();
    }
    const double Now = GetWorld()->GetTimeSeconds();
    const double Leash = Combat->MaxChaseDistance;
    const double HomeDistance = FVector::Dist2D(Unit->GetActorLocation(), Home);
    if (HomeDistance > Leash)
    {
        bReturning = true;
    }
    if (HomeDistance <= 75.0)
    {
        bReturning = false;
    }

    TArray<AActor*> Seen;
    GetPerceptionComponent()->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), Seen);
    APawn* Best = nullptr;
    double BestDistance = TNumericLimits<double>::Max();
    for (AActor* Actor : Seen)
    {
        APawn* Candidate = Cast<APawn>(Actor);
        if (bReturning || !IsLivingCombatant(Candidate) || !Candidate->IsPlayerControlled() || FVector::Dist2D(Home, Candidate->GetActorLocation()) > Leash)
        {
            continue;
        }
        const double Distance = Unit->GetDistanceTo(Candidate);
        if (Candidate == Target.Get() || Distance < BestDistance)
        {
            Best = Candidate;
            BestDistance = Distance;
            if (Candidate == Target.Get())
            {
                break;
            }
        }
    }

    bVisible = Best != nullptr;
    if (Best)
    {
        Target = Best;
        LastSeen = Best->GetActorLocation();
        LastSeenTime = Now;
    }
    else if (bReturning || !IsLivingCombatant(Target.Get()) || !Target->IsPlayerControlled() || Now - LastSeenTime >= Combat->TargetMemoryTime)
    {
        Target.Reset();
    }

    const bool bHasSight = Best && LineOfSightTo(Best);
    const bool bClose = bHasSight && Combat->IsInRange(Best);
    if (Combat->bUseDuelTactics && !bUsingTree)
    {
        const float Reach = FMath::Max(Combat->AttackRange, 1.0f);
        const float EngageDistance = Reach * (DuelTarget.IsValid() ? 2.6f : 2.1f);
        if (bHasSight && Fighter && BestDistance <= EngageDistance)
        {
            UpdateDuel(Fighter, CastChecked<AACT_CharacterBase>(Best), Now);
            return;
        }
        if (DuelTarget.IsValid() || bGuarding)
        {
            ResetDuel();
            if (!bHasSight)
            {
                StopMovement();
            }
        }
    }
    const bool bAttacking = Combat->IsAttacking();
    UCharacterMovementComponent* Movement = Unit->GetCharacterMovement();
    if (!bAttacking)
    {
        DesiredMoveSpeed = bClose ? Combat->CombatMoveSpeed : Combat->ChaseSpeed;
        Movement->bOrientRotationToMovement = !bClose;
        Movement->bUseControllerDesiredRotation = bClose;
        if (bClose)
        {
            SetFocus(Best);
        }
        else
        {
            ClearFocus(EAIFocusPriority::Gameplay);
        }
    }
    else
    {
        Movement->bUseControllerDesiredRotation = false;
    }

    if (bUsingTree)
    {
        UBlackboardComponent* Board = GetBlackboardComponent();
        Board->SetValueAsVector(TEXT("LastKnownLocation"), LastSeen);
        Board->SetValueAsBool(TEXT("CanSeeTarget"), bVisible);
        Board->SetValueAsBool(TEXT("InAttackRange"), bClose);
        Board->SetValueAsObject(TEXT("TargetActor"), Target.Get());
        return;
    }

    if (bAttacking)
    {
        return;
    }
    if (bClose)
    {
        TryAttackTarget();
        return;
    }

    const FVector Destination = Best ? Best->GetActorLocation() : (Target.IsValid() ? LastSeen : Home);
    const float Radius = Best ? FMath::Clamp(Combat->AttackRange - 25.0f, 5.0f, 60.0f) : 50.0f;
    if (FVector::Dist2D(Unit->GetActorLocation(), Destination) <= Radius)
    {
        if (GetMoveStatus() != EPathFollowingStatus::Idle)
        {
            StopMovement();
        }
    }
    else if (GetMoveStatus() == EPathFollowingStatus::Idle || FVector::Dist2D(MoveGoal, Destination) > 100.0f)
    {
        MoveGoal = Destination;
        MoveToLocation(Destination, Radius, false, true, true, false, nullptr, false);
    }
}


void AACT_AIController::ReleaseGuard()
{
    if (!bGuarding)
    {
        return;
    }
    bGuarding = false;
    if (APawn* Unit = GetPawn())
    {
        FGameplayEventData Payload;
        Payload.EventTag = ACTTags::Event_Defend_Release;
        Payload.Target = Unit;
        UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Unit, Payload.EventTag, Payload);
    }
}

void AACT_AIController::ResetDuel()
{
    ReleaseGuard();
    Duel = ACTDuel::FPlanner();
    DuelTarget.Reset();
    bFinishingAttack = false;
    NextMoveTime = 0.0;
    NextSideChange = 0.0;
}

void AACT_AIController::MoveInDuel(const FVector& Destination, double Now)
{
    if (Now < NextMoveTime)
    {
        return;
    }

    NextMoveTime = Now + 0.25;
    if (GetMoveStatus() != EPathFollowingStatus::Idle && FVector::Dist2D(MoveGoal, Destination) < 45.0)
    {
        return;
    }

    MoveGoal = Destination;
    const auto Result = MoveToLocation(Destination, 15.0f, false, true, true, true, nullptr, false);
    if (Result == EPathFollowingRequestResult::Failed)
    {
        CircleSide *= -1.0f;
        NextSideChange = Now + 1.0;
    }
}

void AACT_AIController::UpdateDuel(AACT_CharacterBase* Fighter, AACT_CharacterBase* Opponent, double Now)
{
    using ACTDuel::EAction;
    if (DuelTarget.Get() != Opponent)
    {
        ResetDuel();
        // Let the next move replace the chase path without braking to zero.
        MoveGoal = FVector(TNumericLimits<float>::Max());
        DuelTarget = Opponent;
    }

    UCharacterMovementComponent* Movement = Fighter->GetCharacterMovement();
    Movement->bOrientRotationToMovement = false;
    SetFocus(Opponent);
    if (Combat->IsAttacking())
    {
        Movement->bUseControllerDesiredRotation = false;
        bFinishingAttack = true;
        return;
    }

    Movement->bUseControllerDesiredRotation = true;
    DesiredMoveSpeed = Combat->CombatMoveSpeed;
    if (bFinishingAttack)
    {
        bFinishingAttack = false;
        Duel.AfterAttack(Now, Combat->ObservationTime);
    }

    const FVector EnemyLocation = Opponent->GetActorLocation();
    const FVector Away = (Fighter->GetActorLocation() - EnemyLocation).GetSafeNormal2D();
    const float Reach = FMath::Max(1.0f, Combat->AttackRange);
    const float Distance = Fighter->GetDistanceTo(Opponent);
    const UAbilitySystemComponent* OtherASC = Opponent->GetAbilitySystemComponent();
    const bool bSwing = Opponent->GetAttackComponent()->IsComboActive();
    const bool bRecovering = bSwing && Opponent->GetAttackComponent()->OnRecoveryCancel.IsBound();
    const bool bThreat = bSwing && !bRecovering && Distance <= Reach * 1.55f
        && FVector::DotProduct(Opponent->GetActorForwardVector(), Away) > 0.25;
    const bool bOpening = bRecovering || Opponent->GetCombatState()->IsLocked();
    const ACTDuel::FObservation View{
        Now, Distance / Reach, Combat->IsAttackReady() && Fighter->GetCombatState()->CanAttack(),
        bThreat, bOpening, OtherASC->HasMatchingGameplayTag(ACTTags::State_Dodging),
        Fighter->GetCombatState()->CanDefend() && Fighter->GetDamageComponent()->GetGuardWeapon(),
        OtherASC->HasMatchingGameplayTag(ACTTags::State_Blocking),
        Combat->ReactionDelay, Combat->GuardChance, Combat->ObservationTime
    };

    const EAction Previous = Duel.Action;
    EAction Action = Duel.Decide(View, FMath::FRand());
    if (Action != Previous)
    {
        NextMoveTime = 0.0;
    }
    if (bGuarding && !Fighter->GetAbilitySystemComponent()->HasMatchingGameplayTag(ACTTags::State_Blocking))
    {
        bGuarding = false;
        if (Action == EAction::Guard)
        {
            Action = Duel.Choose(EAction::Retreat, Now + 0.45);
        }
    }
    if (Action != EAction::Guard)
    {
        ReleaseGuard();
    }
    if (Action == EAction::Guard && !bGuarding)
    {
        // Direct activation avoids arming the player's timed perfect-block input.
        bGuarding = Fighter->TryActivateAbilityByTag(ACTTags::Ability_Defend)
            && Fighter->GetAbilitySystemComponent()->HasMatchingGameplayTag(ACTTags::State_Blocking);
        if (!bGuarding)
        {
            Action = Duel.Choose(EAction::Retreat, Now + 0.45);
        }
    }

    if (Action == EAction::Watch || Action == EAction::Guard || Action == EAction::Strike)
    {
        if (GetMoveStatus() != EPathFollowingStatus::Idle)
        {
            StopMovement();
        }
        if (Action == EAction::Strike && TryAttackTarget())
        {
            bFinishingAttack = true;
            Movement->bUseControllerDesiredRotation = false;
        }
        return;
    }

    FVector Goal;
    if (Action == EAction::Advance)
    {
        const float ChaseAlpha = FMath::Clamp((Distance / Reach - 1.2f) / 0.9f, 0.0f, 1.0f);
        DesiredMoveSpeed = FMath::Lerp(Combat->CombatMoveSpeed, Combat->ChaseSpeed, ChaseAlpha);
        Goal = EnemyLocation + Away * (Reach * 0.78f);
    }
    else if (Action == EAction::Retreat)
    {
        Goal = Fighter->GetActorLocation() + Away * (Reach * 0.7f);
    }
    else
    {
        if (Now >= NextSideChange)
        {
            CircleSide = FMath::RandBool() ? 1.0f : -1.0f;
            NextSideChange = Now + FMath::FRandRange(1.5f, 3.0f);
        }
        const FVector Radial = Away.RotateAngleAxis(40.0f * CircleSide, FVector::UpVector);
        Goal = EnemyLocation + Radial * (Reach * Combat->CircleRangeScale);
    }
    if (FVector::Dist2D(Goal, Home) > Combat->MaxChaseDistance)
    {
        Goal = EnemyLocation + Away * (Reach * 0.8f);
    }
    MoveInDuel(Goal, Now);
}
