#include "Controller/ACT_AIController.h"
#include "Combat/ACT_CombatStateComponent.h"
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

    Home = LastSeen = InPawn->GetActorLocation();
    Sight->SightRadius = Combat->SightRadius;
    Sight->LoseSightRadius = FMath::Max(Combat->SightRadius, Combat->LoseSightRadius);
    Sight->PeripheralVisionAngleDegrees = Combat->PeripheralVisionAngle;
    GetPerceptionComponent()->ConfigureSense(*Sight);
    GetPerceptionComponent()->RequestStimuliListenerUpdate();

    if (Combat->BehaviorTree && Combat->BehaviorTree->BlackboardAsset)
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

void AACT_AIController::OnUnPossess()
{
    GetWorldTimerManager().ClearTimer(UpdateTimer);
    ClearFocus(EAIFocusPriority::Gameplay);
    Target.Reset();
    Combat = nullptr;
    bVisible = bReturning = bUsingTree = false;
    Super::OnUnPossess();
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
    return Combat->TryAttack(Target.Get());
}

void AACT_AIController::UpdateCombat()
{
    ACharacter* Unit = GetCharacter();
    if (!Combat || !IsLivingCombatant(Unit))
    {
        GetWorldTimerManager().ClearTimer(UpdateTimer);
        StopMovement();
        ClearFocus(EAIFocusPriority::Gameplay);
        if (GetBrainComponent())
        {
            GetBrainComponent()->StopLogic(TEXT("Enemy inactive"));
        }
        return;
    }

    const AACT_CharacterBase* Fighter = Cast<AACT_CharacterBase>(Unit);
    if (Fighter && Fighter->GetCombatState()->IsLocked())
    {
        StopMovement();
        return;
    }
    Combat->UpdateCooldown();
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

    const bool bClose = Best && Combat->IsInRange(Best) && LineOfSightTo(Best);
    const bool bAttacking = Combat->IsAttacking();
    UCharacterMovementComponent* Movement = Unit->GetCharacterMovement();
    if (!bAttacking)
    {
        Movement->MaxWalkSpeed = bClose ? Combat->CombatMoveSpeed : Combat->ChaseSpeed;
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
