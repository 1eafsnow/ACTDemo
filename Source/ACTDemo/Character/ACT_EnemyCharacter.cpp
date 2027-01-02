#include "Character/ACT_EnemyCharacter.h"
#include "Controller/ACT_AIController.h"
#include "GameFramework/Controller.h"
#include "Debug/ACT_Debug.h"
#include "Components/WidgetComponent.h"
#include "UI/ACT_EnemyStatusWidget.h"
#include "Ability/ACT_AttributeSet.h"
#include "Ability/ACT_GameplayAbility_Defend.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "AI/ACT_AICombatComponent.h"

AACT_EnemyCharacter::AACT_EnemyCharacter()
{
    AICombat = CreateDefaultSubobject<UACT_AICombatComponent>(TEXT("AICombat"));
    StatusWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("StatusWidgetComponent"));
    StatusWidgetComponent->SetupAttachment(GetRootComponent());
    StatusWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
    StatusWidgetComponent->SetWidgetClass(UACT_EnemyStatusWidget::StaticClass());
    StatusWidgetComponent->SetDrawSize(FVector2D(180, 24));
    StatusWidgetComponent->SetPivot(FVector2D(0.5f, 1.0f));
    StatusWidgetComponent->SetRelativeLocation(FVector(0, 0, 120));
    StatusWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    StatusWidgetComponent->SetGenerateOverlapEvents(false);
    StatusWidgetComponent->SetCanEverAffectNavigation(false);

    AIControllerClass = AACT_AIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AACT_EnemyCharacter::BeginPlay()
{
    if (HasAuthority() && AICombat->bUseDuelTactics && AICombat->GuardChance > 0.0f)
    {
        const bool bHasGuard = DefaultAbilities.ContainsByPredicate([](const TSubclassOf<UGameplayAbility>& Ability)
        {
            return Ability && Ability->IsChildOf(UACT_GameplayAbility_Defend::StaticClass());
        });
        if (!bHasGuard)
        {
            DefaultAbilities.Add(UACT_GameplayAbility_Defend::StaticClass());
        }
    }
    Super::BeginPlay();
    UE_LOG(LogTemp, Display, TEXT("[AICombo] init v3 enemy=%s authority=%d controller=%s"),
        *GetName(), HasAuthority(), *GetNameSafe(GetController()));
    if (GetNetMode() == NM_DedicatedServer)
    {
        return;
    }

    ACTDebug::Screen(TEXT("[AICombo] v3 loaded"), 73103, 4.0f, FColor::Green);
    StatusWidgetComponent->InitWidget();
    UACT_EnemyStatusWidget* Widget = Cast<UACT_EnemyStatusWidget>(StatusWidgetComponent->GetUserWidgetObject());
    if (!Widget)
    {
        UE_LOG(LogTemp, Warning, TEXT("%s requires an ACT_EnemyStatusWidget subclass."), *GetName());
        return;
    }
    Widget->BindAbilitySystem(GetAbilitySystemComponent());
    UpdateStatusVisibility();
    GetWorldTimerManager().SetTimer(StatusVisibilityTimer, this, &AACT_EnemyCharacter::UpdateStatusVisibility, 0.2f, true);
}

void AACT_EnemyCharacter::UpdateStatusVisibility()
{
    const AACT_CharacterBase* Player = Cast<AACT_CharacterBase>(UGameplayStatics::GetPlayerPawn(this, 0));
    const UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    const bool bTargeted = Player && Player->GetLockTarget() == this;
    const bool bNearby = Player && (StatusMaxDistance <= 0.0f || GetSquaredDistanceTo(Player) <= FMath::Square(StatusMaxDistance));
    const bool bInjured = bHideFullHealth && bNearby && ASC && ASC->GetNumericAttribute(UACT_AttributeSet::GetHealthAttribute())
        < ASC->GetNumericAttribute(UACT_AttributeSet::GetMaxHealthAttribute());
    const bool bShow = bTargeted || (bNearby && (!bHideFullHealth || bInjured));
    if (StatusWidgetComponent->IsVisible() != bShow)
    {
        StatusWidgetComponent->SetVisibility(bShow);
    }
    if (UACT_EnemyStatusWidget* Widget = Cast<UACT_EnemyStatusWidget>(StatusWidgetComponent->GetUserWidgetObject()))
    {
        Widget->SetTargeted(bTargeted);
    }
}

void AACT_EnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    GetWorldTimerManager().ClearTimer(StatusVisibilityTimer);
    if (UACT_EnemyStatusWidget* Widget = Cast<UACT_EnemyStatusWidget>(StatusWidgetComponent->GetUserWidgetObject()))
    {
        Widget->UnbindAbilitySystem();
    }
    Super::EndPlay(EndPlayReason);
}
