// Fill out your copyright notice in the Description page of Project Settings.

#include "Animation/ACT_AnimInstanceBase.h"
#include "Combat/ACT_GameplayTags.h"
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

void UACT_AnimInstanceBase::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);

    bUseDefenseLocomotion = false;
    bIsDefending = false;
    DefenseDatabase = nullptr;
    const ACharacter* OwnerCharacter = Cast<ACharacter>(TryGetPawnOwner());

    if (!OwnerCharacter)
    {
        GroundSpeed = 0.0f;
        bIsInAir = false;
        bHasAcceleration = false;
        return;
    }

    const UCharacterMovementComponent* Movement = OwnerCharacter->GetCharacterMovement();

    if (!Movement)
    {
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
            // Keep the guard pose under the montage without granting damage reduction.
            bUseDefenseLocomotion = bIsDefending
                && (ASC->HasMatchingGameplayTag(ACTTags::State_Blocking)
                    || ASC->HasMatchingGameplayTag(ACTTags::State_Staggered_PerfectBlock))
                && Movement->IsMovingOnGround() && Weapon->bCanDefend
                && IsValid(Equipment->GetEquippedWeapon()) && IsValid(DefenseDatabase.Get());
        }
    }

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

    constexpr auto InterruptMode = EPoseSearchInterruptMode::InterruptOnDatabaseChange;
    if (bUseDefenseLocomotion && DefenseDatabase)
    {
        UMotionMatchingAnimNodeLibrary::SetDatabaseToSearch(MotionNode, DefenseDatabase.Get(), InterruptMode);
        return true;
    }

    UMotionMatchingAnimNodeLibrary::ResetDatabasesToSearch(MotionNode, InterruptMode);
    return false;
}
