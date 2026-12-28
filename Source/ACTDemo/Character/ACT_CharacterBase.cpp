// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/ACT_CharacterBase.h"
#include "Components/PrimitiveComponent.h"
#include "Combat/ACT_GameplayTags.h"
#include "Combat/ACT_CombatStateComponent.h"
#include "Combat/ACT_CombatInputComponent.h"
#include "Combat/ACT_AttackComponent.h"
#include "Debug/ACT_Debug.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Ability/ACT_AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Weapon/ACT_EquipmentComponent.h"
#include "Ability/ACT_AttributeSet.h"
#include "Combat/ACT_DamageComponent.h"

// Sets default values
AACT_CharacterBase::AACT_CharacterBase()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    // Rotate toward the movement direction by default.
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);

    CombatInput = CreateDefaultSubobject<UACT_CombatInputComponent>(TEXT("CombatInput"));
    CombatState = CreateDefaultSubobject<UACT_CombatStateComponent>(TEXT("CombatState"));
    AbilitySystemComponent = CreateDefaultSubobject<UACT_AbilitySystemComponent>(TEXT("AbilitySystemComponent"));
    AttackComponent = CreateDefaultSubobject<UACT_AttackComponent>(TEXT("AttackComponent"));
    EquipmentComponent = CreateDefaultSubobject<UACT_EquipmentComponent>(TEXT("EquipmentComponent"));

    AttributeSet = CreateDefaultSubobject<UACT_AttributeSet>(TEXT("AttributeSet"));
    DamageComponent = CreateDefaultSubobject<UACT_DamageComponent>(TEXT("DamageComponent"));
}

// Called when the game starts or when spawned
void AACT_CharacterBase::BeginPlay()
{
	Super::BeginPlay();

    InitializeAbilityActorInfo();
    GrantDefaultAbilities();
}

// Called every frame
void AACT_CharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

    if (bHadLockTarget)
    {
        UpdateTargetLock(DeltaTime);
    }
}

void AACT_CharacterBase::MoveInWorldDirection(FVector Direction, float Scale)
{
    if (!CombatState->CanMove())
    {
        return;
    }

    AddMovementInput(Direction.GetSafeNormal2D(), Scale);
}

void AACT_CharacterBase::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);

    InitializeAbilityActorInfo();
}

void AACT_CharacterBase::OnRep_Controller()
{
    Super::OnRep_Controller();

    InitializeAbilityActorInfo();
}

UAbilitySystemComponent* AACT_CharacterBase::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent;
}

void AACT_CharacterBase::InitializeAbilityActorInfo()
{
    if (AbilitySystemComponent)
    {
        AbilitySystemComponent->InitAbilityActorInfo(this, this);
    }
}

void AACT_CharacterBase::GrantDefaultAbilities()
{
    AbilitySystemComponent->GrantDefaults(DefaultAbilities);
}

void AACT_CharacterBase::StopCombatForDeath()
{
    CombatInput->ResetInput();
    AttackComponent->ClearResumeWindow();
    CombatState->EndStagger(false);
    AbilitySystemComponent->CancelAllAbilities();

    // A standing capsule can still retract the camera boom after the mesh falls.
    TInlineComponentArray<UPrimitiveComponent*> BodyComponents;
    GetComponents(BodyComponents);
    for (UPrimitiveComponent* Body : BodyComponents)
    {
        if (IsValid(Body))
        {
            Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
        }
    }

    AttackComponent->CloseAttackWindows();
    ConsumeMovementInputVector();
    SetMoveIntent(FVector::ZeroVector);
    UnlockTarget();
    if (Controller)
    {
        Controller->StopMovement();
    }
    GetCharacterMovement()->StopMovementImmediately();
}

bool AACT_CharacterBase::TryActivateAbilityByTag(FGameplayTag AbilityTag)
{
    return AbilitySystemComponent->ActivateCombatAbility(AbilityTag);
}

static bool IsDeadLockTarget(AActor* Actor)
{
    const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Actor);
    return ASC && ASC->HasMatchingGameplayTag(ACTTags::State_Dead);
}

void AACT_CharacterBase::ToggleTargetLock()
{
    if (IsDeadLockTarget(this))
    {
        return;
    }

    if (bHadLockTarget)
    {
        UnlockTarget();
        return;
    }

    AActor* NewTarget = FindLockTarget();

    if (!NewTarget || !Controller)
    {
        ACTDebug::Screen(TEXT("FindLockTarget Failed"));
        return;
    }

    LockTarget = NewTarget;
    bHadLockTarget = true;

    bPreviousOrientRotationToMovement = GetCharacterMovement()->bOrientRotationToMovement;
    GetCharacterMovement()->bOrientRotationToMovement = false;

    SetActorTickEnabled(true);
}

void AACT_CharacterBase::UnlockTarget()
{
    LockTarget.Reset();
    bHadLockTarget = false;

    GetCharacterMovement()->bOrientRotationToMovement = bPreviousOrientRotationToMovement;
    SetActorTickEnabled(false);
}

bool AACT_CharacterBase::IsTargetLocked() const
{
    return bHadLockTarget && LockTarget.IsValid();
}

AActor* AACT_CharacterBase::GetLockTarget() const
{
    return LockTarget.Get();
}

AActor* AACT_CharacterBase::FindLockTarget() const
{
    if (!Controller || !GetWorld())
    {
        return nullptr;
    }

    const FVector Origin = GetActorLocation();
    const FVector ViewDirection = Controller->GetControlRotation().Vector().GetSafeNormal2D();
    const float MinimumDot = FMath::Cos(FMath::DegreesToRadians(LockSearchHalfAngle));

    AActor* BestTarget = nullptr;
    float BestDistanceSquared = FMath::Square(LockSearchDistance);

    for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
    {
        ACharacter* Candidate = *It;

        if (!IsValid(Candidate) || Candidate == this || !Candidate->ActorHasTag(LockTargetTag) || IsDeadLockTarget(Candidate))
        {
            continue;
        }

        const FVector Offset = Candidate->GetActorLocation() - Origin;
        const float DistanceSquared = Offset.SizeSquared();

        if (DistanceSquared > BestDistanceSquared)
        {
            continue;
        }

        const FVector Direction = Offset.GetSafeNormal2D();

        if (Direction.IsNearlyZero() || FVector::DotProduct(ViewDirection, Direction) < MinimumDot)
        {
            continue;
        }

        BestTarget = Candidate;
        BestDistanceSquared = DistanceSquared;
    }

    return BestTarget;
}

void AACT_CharacterBase::UpdateTargetLock(float DeltaTime)
{
    AActor* Target = LockTarget.Get();

    if (!IsValid(Target) || IsDeadLockTarget(Target) || !Controller || FVector::DistSquared(GetActorLocation(), Target->GetActorLocation()) > FMath::Square(LockBreakDistance))
    {
        UnlockTarget();
        return;
    }

    const FVector TargetOffset = Target->GetActorLocation() - GetActorLocation();
    const FRotator TargetRotation = TargetOffset.Rotation();

    const FRotator CurrentControlRotation = Controller->GetControlRotation();
    const FRotator TargetCameraRotation(TargetRotation.Pitch - LockCameraDownPitch, TargetRotation.Yaw, 0.0f);
    const FRotator NewControlRotation = FMath::RInterpTo(CurrentControlRotation, TargetCameraRotation, DeltaTime, LockCameraRotationSpeed);
    Controller->SetControlRotation(NewControlRotation);

    // Keep the camera tracking while preserving the sampled root motion direction.
    if (!CombatState->CanRotate())
    {
        return;
    }

    const FRotator CurrentCharacterRotation = GetActorRotation();
    const FRotator TargetCharacterRotation(0.0f, TargetRotation.Yaw, 0.0f);
    const FRotator NewCharacterRotation = FMath::RInterpTo(CurrentCharacterRotation, TargetCharacterRotation, DeltaTime, LockCharacterRotationSpeed);
    SetActorRotation(NewCharacterRotation);
}

void AACT_CharacterBase::SetMoveIntent(const FVector& Direction)
{
    const bool bPreviouslyHadInput = HasMoveIntent();

    MoveIntent = Direction.GetClampedToMaxSize2D(1.0f);

    if (!bPreviouslyHadInput && HasMoveIntent())
    {
        FGameplayEventData EventData;
        EventData.EventTag = ACTTags::Event_Move_Input;
        EventData.Instigator = this;

        UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(this, EventData.EventTag, EventData);
    }
}

bool AACT_CharacterBase::HasMoveIntent() const
{
    constexpr float InputThreshold = 0.1f;
    return MoveIntent.SizeSquared2D() > FMath::Square(InputThreshold);
}

UACT_EquipmentComponent* AACT_CharacterBase::GetEquipmentComponent() const
{
    return EquipmentComponent;
}

void AACT_CharacterBase::SetDefenseMovement(bool bEnabled)
{
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    if (!Movement || !DamageComponent || bDefenseMovement == bEnabled)
    {
        return;
    }

    bDefenseMovement = bEnabled;
    if (bEnabled)
    {
        SavedWalkSpeed = Movement->MaxWalkSpeed;
        Movement->MaxWalkSpeed = FMath::Min(SavedWalkSpeed, DamageComponent->DefenseMoveSpeed);
    }
    else
    {
        Movement->MaxWalkSpeed = SavedWalkSpeed;
    }
}
