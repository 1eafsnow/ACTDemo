// Fill out your copyright notice in the Description page of Project Settings.

#include "Animation/ACT_AnimInstanceBase.h"
#include "AnimNodes/AnimNode_Slot.h"
#include "Animation/AnimMontage.h"
#include "PoseSearch/PoseSearchResult.h"
#include "UObject/UnrealType.h"
#include "Combat/ACT_GameplayTags.h"
#include "CoreGlobals.h"
#include "AbilitySystemComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "Character/ACT_EnemyCharacter.h"
#include "Weapon/ACT_EquipmentComponent.h"
#include "Weapon/ACT_Weapon.h"
#include "Weapon/ACT_WeaponData.h"
#include "PoseSearch/MotionMatchingAnimNodeLibrary.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "PoseSearch/PoseSearchLibrary.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

void UACT_AnimInstanceBase::SetGuardSourceUpdates(bool bEnabled)
{
    if (bUpdatingGuardSource == bEnabled)
    {
        return;
    }

    // Full-weight montage slots can skip their source entirely. Keep the locomotion
    // graph running until the guard pose is revealed, including nested slots.
    bUpdatingGuardSource = bEnabled;
    UE_LOG(LogTemp, Verbose, TEXT("[GuardPose] %s source updates=%d frame=%lld"), *GetNameSafe(TryGetPawnOwner()), bEnabled, static_cast<long long>(GFrameCounter));
    for (TFieldIterator<FStructProperty> It(GetClass()); It; ++It)
    {
        const FStructProperty* Property = *It;
        if (Property->Struct != FAnimNode_Slot::StaticStruct())
        {
            continue;
        }

        FAnimNode_Slot* Slot = Property->ContainerPtrToValuePtr<FAnimNode_Slot>(this);
        if (bEnabled && !Slot->bAlwaysUpdateSourcePose)
        {
            OverriddenGuardSlots.Add(Property->GetFName());
            Slot->bAlwaysUpdateSourcePose = true;
        }
        else if (!bEnabled && OverriddenGuardSlots.Contains(Property->GetFName()))
        {
            Slot->bAlwaysUpdateSourcePose = false;
        }
    }
    if (!bEnabled)
    {
        OverriddenGuardSlots.Reset();
    }
}

void UACT_AnimInstanceBase::NativeUninitializeAnimation()
{
    SetGuardSourceUpdates(false);
    Super::NativeUninitializeAnimation();
}

void UACT_AnimInstanceBase::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);

    const float PreviousSlowTime = EnemySlowTime;
    EnemySlowTime = 0.0f;
    bTraceEnemyGait = false;
    bUseDefenseLocomotion = false;
    bIsDefending = false;
    DefenseDatabase = nullptr;
    UPoseSearchDatabase* PreviousDatabase = ActiveLocomotionDatabase.Get();
    ActiveLocomotionDatabase = nullptr;
    const ACharacter* OwnerCharacter = Cast<ACharacter>(TryGetPawnOwner());

    if (!OwnerCharacter)
    {
        SetGuardSourceUpdates(false);
        GroundSpeed = 0.0f;
        bIsInAir = false;
        bHasAcceleration = false;
        return;
    }

    const UCharacterMovementComponent* Movement = OwnerCharacter->GetCharacterMovement();

    if (!Movement)
    {
        SetGuardSourceUpdates(false);
        GroundSpeed = 0.0f;
        bIsInAir = false;
        bHasAcceleration = false;
        return;
    }

    GroundSpeed = OwnerCharacter->GetVelocity().Size2D();
    const bool bEnemy = OwnerCharacter->IsA<AACT_EnemyCharacter>() && !OwnerCharacter->IsPlayerControlled();
    bTraceEnemyGait = bEnemy && (GroundSpeed > 1.0f || PreviousDatabase);
    if (const AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(OwnerCharacter))
    {
        const UAbilitySystemComponent* ASC = Avatar->GetAbilitySystemComponent();
        static const FGameplayTag DefendingTag = ACTTags::State_Defending;
        bIsDefending = ASC && ASC->HasMatchingGameplayTag(DefendingTag);
        const UACT_EquipmentComponent* Equipment = Avatar->GetEquipmentComponent();
        const UACT_WeaponData* Weapon = Equipment ? Equipment->GetWeaponData() : nullptr;
        if (IsValid(Weapon) && IsValid(Equipment->GetEquippedWeapon()))
        {
            DefenseDatabase = Weapon->DefenseDatabase;
            if (bIsDefending && UE_LOG_ACTIVE(LogTemp, VeryVerbose))
            {
                UAnimMontage* Perfect = Weapon->PerfectBlockMontage.Get();
                const FAnimMontageInstance* Instance = Perfect ? GetActiveInstanceForMontage(Perfect) : nullptr;
                UE_LOG(LogTemp, VeryVerbose, TEXT("[GuardPose] frame=%lld instance=%s owner=%s active=%s perfectWeight=%.3f position=%.3f"),
                    static_cast<long long>(GFrameCounter), *GetName(), *GetNameSafe(Avatar), *GetNameSafe(GetCurrentActiveMontage()),
                    Instance ? Instance->GetWeight() : 0.0f, Instance ? Instance->GetPosition() : -1.0f);
            }
            bUseDefenseLocomotion = bIsDefending
                && ASC->HasMatchingGameplayTag(ACTTags::State_Blocking)
                && Movement->IsMovingOnGround() && Weapon->bCanDefend
                && IsValid(DefenseDatabase.Get());

            if (bUseDefenseLocomotion)
            {
                ActiveLocomotionDatabase = DefenseDatabase;
            }
            else if (Movement->IsMovingOnGround())
            {
                const float EnterSpeed = FMath::Max(1.0f, Weapon->RunEnterSpeed);
                const float ExitSpeed = FMath::Clamp(Weapon->RunExitSpeed, 0.0f, EnterSpeed);
                const bool bWasRunning = PreviousDatabase && PreviousDatabase == Weapon->RunDatabase.Get();
                const bool bMoving = GroundSpeed > 1.0f;
                bool bRun = bMoving && (GroundSpeed >= EnterSpeed || (bWasRunning && GroundSpeed > ExitSpeed));

                // Brief path updates can drop speed for one frame. Keep the run cycle
                // through a short dip, with a tighter limit at a full stop.
                if (bEnemy && bWasRunning && !bRun)
                {
                    EnemySlowTime = PreviousSlowTime + DeltaSeconds;
                    bRun = EnemySlowTime < (bMoving ? 0.12f : 0.045f);
                }
                if (bRun || bMoving)
                {
                    ActiveLocomotionDatabase = bRun ? Weapon->RunDatabase : Weapon->WalkDatabase;
                }
            }
        }
    }

    // Start updating under the entry montage, before a perfect block can replace it.
    SetGuardSourceUpdates(bUseDefenseLocomotion);
    bIsInAir = Movement->IsFalling();
    bHasAcceleration = !Movement->GetCurrentAcceleration().IsNearlyZero();
}

bool UACT_AnimInstanceBase::UpdateDefenseLocomotion(const FAnimNodeReference& Node)
{
    FMotionMatchingAnimNodeReference MotionNode;
    bool bConverted = false;
    UMotionMatchingAnimNodeLibrary::ConvertToMotionMatchingNodePure(Node, MotionNode, bConverted);
    if (!bConverted)
    {
        return false;
    }

    // On Update exposes the preceding search result, before the new request.
    if ((bUseDefenseLocomotion || bTraceEnemyGait) && UE_LOG_ACTIVE(LogTemp, VeryVerbose))
    {
        FPoseSearchBlueprintResult LastResult;
        bool bValid = false;
        UMotionMatchingAnimNodeLibrary::GetMotionMatchingSearchResult(MotionNode, LastResult, bValid);
        UE_LOG(LogTemp, VeryVerbose, TEXT("[%s] frame=%lld instance=%s speed=%.1f requested=%s valid=%d lastDB=%s lastAnim=%s time=%.3f"),
            bUseDefenseLocomotion ? TEXT("GuardPose") : TEXT("EnemyGait"),
            static_cast<long long>(GFrameCounter), *GetName(), GroundSpeed,
            ActiveLocomotionDatabase ? *GetNameSafe(ActiveLocomotionDatabase.Get()) : TEXT("Default"), bValid,
            bValid ? *GetNameSafe(LastResult.SelectedDatabase.Get()) : TEXT("None"),
            bValid ? *GetNameSafe(LastResult.SelectedAnim.Get()) : TEXT("None"), bValid ? LastResult.SelectedTime : -1.0f);
    }

    if (ActiveLocomotionDatabase)
    {
        UMotionMatchingAnimNodeLibrary::SetDatabaseToSearch(MotionNode, ActiveLocomotionDatabase.Get(),
            EPoseSearchInterruptMode::InterruptOnDatabaseChangeAndInvalidateContinuingPose);
        return bUseDefenseLocomotion;
    }

    UMotionMatchingAnimNodeLibrary::ResetDatabasesToSearch(MotionNode, EPoseSearchInterruptMode::InterruptOnDatabaseChange);
    return false;
}
