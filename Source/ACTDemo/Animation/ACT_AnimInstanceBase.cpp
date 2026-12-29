// Fill out your copyright notice in the Description page of Project Settings.

#include "Animation/ACT_AnimInstanceBase.h"
#include "AnimNodes/AnimNode_Slot.h"
#include "UObject/UnrealType.h"
#include "Combat/ACT_GameplayTags.h"
#include "CoreGlobals.h"
#include "AbilitySystemComponent.h"
#include "Character/ACT_CharacterBase.h"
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

    bUseDefenseLocomotion = false;
    bIsDefending = false;
    DefenseDatabase = nullptr;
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

    if (const AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(OwnerCharacter))
    {
        const UAbilitySystemComponent* ASC = Avatar->GetAbilitySystemComponent();
        static const FGameplayTag DefendingTag = ACTTags::State_Defending;
        bIsDefending = ASC && ASC->HasMatchingGameplayTag(DefendingTag);
        const UACT_EquipmentComponent* Equipment = Avatar->GetEquipmentComponent();
        const UACT_WeaponData* Weapon = Equipment ? Equipment->GetWeaponData() : nullptr;
        if (Weapon)
        {
            DefenseDatabase = Weapon->DefenseDatabase;
            bUseDefenseLocomotion = bIsDefending
                && ASC->HasMatchingGameplayTag(ACTTags::State_Blocking)
                && Movement->IsMovingOnGround() && Weapon->bCanDefend
                && IsValid(Equipment->GetEquippedWeapon()) && IsValid(DefenseDatabase.Get());
        }
    }

    // Start updating under the entry montage, before a perfect block can replace it.
    SetGuardSourceUpdates(bUseDefenseLocomotion);
    GroundSpeed = OwnerCharacter->GetVelocity().Size2D();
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

    if (bUseDefenseLocomotion && DefenseDatabase)
    {
        UE_LOG(LogTemp, VeryVerbose, TEXT("[GuardPose] Motion Matching requested %s"), *GetNameSafe(DefenseDatabase.Get()));
        UMotionMatchingAnimNodeLibrary::SetDatabaseToSearch(MotionNode, DefenseDatabase.Get(),
            EPoseSearchInterruptMode::InterruptOnDatabaseChangeAndInvalidateContinuingPose);
        return true;
    }

    UMotionMatchingAnimNodeLibrary::ResetDatabasesToSearch(MotionNode, EPoseSearchInterruptMode::InterruptOnDatabaseChange);
    return false;
}
