// Fill out your copyright notice in the Description page of Project Settings.

#include "Ability/ACT_GameplayAbility_HitReact.h"
#include "Combat/ACT_GameplayTags.h"
#include "GameFramework/Controller.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Combat/ACT_AttackComponent.h"
#include "Combat/ACT_CombatInputComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"
#include "Abilities/GameplayAbilityTriggerType.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

UACT_GameplayAbility_HitReact::UACT_GameplayAbility_HitReact()
{
    RegisterReactionTriggers();
    bRetriggerInstancedAbility = true;
    SetAssetTags(FGameplayTagContainer(ACTTags::Ability_HitReact));
    ActivationOwnedTags.AddTag(ACTTags::State_HitReacting);
    CancelAbilitiesWithTag.AddTag(ACTTags::Ability_Attack_Combo);
    CancelAbilitiesWithTag.AddTag(ACTTags::Ability_Dodge);
    CancelAbilitiesWithTag.AddTag(ACTTags::Ability_Defend);
}

void UACT_GameplayAbility_HitReact::PostLoad()
{
    Super::PostLoad();
    // Existing Blueprint defaults can replace the native trigger array.
    if (HasAnyFlags(RF_ClassDefaultObject))
    {
        RegisterReactionTriggers();
    }
}

void UACT_GameplayAbility_HitReact::RegisterReactionTriggers()
{
    auto AddTrigger = [this](FGameplayTag Tag)
    {
        const bool bRegistered = AbilityTriggers.ContainsByPredicate([Tag](const FAbilityTriggerData& Entry)
        {
            return Entry.TriggerSource == EGameplayAbilityTriggerSource::GameplayEvent && Entry.TriggerTag == Tag;
        });
        if (!bRegistered)
        {
            FAbilityTriggerData& Entry = AbilityTriggers.AddDefaulted_GetRef();
            Entry.TriggerTag = Tag;
            Entry.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
        }
    };
    AddTrigger(ACTTags::Event_Hit_React);
    AddTrigger(ACTTags::Event_Death);
    AddTrigger(ACTTags::Event_Parried);
}

void UACT_GameplayAbility_HitReact::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!IsActive())
    {
        return;
    }

    const bool bDeathEvent = TriggerEventData && TriggerEventData->EventTag == ACTTags::Event_Death;
    const UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
    const bool bDead = ASC && ASC->HasMatchingGameplayTag(ACTTags::State_Dead);
    if (bDead || bDeathEvent)
    {
        AACT_CharacterBase* Victim = GetCombatAvatar();
        if (bDead && bDeathEvent && Victim && !bDeathPresented)
        {
            bDeathPresented = true;
            PlayDeath(Victim, *TriggerEventData);
        }
        if (IsActive())
        {
            EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        }
        return;
    }

    bDeathPresented = false;
    if (TriggerEventData && TriggerEventData->EventTag == ACTTags::Event_Parried)
    {
        UAnimMontage* Recoil = ParriedMontage ? ParriedMontage.Get() : HitReactMontage.Get();
        UAnimInstance* Anim = ActorInfo ? ActorInfo->GetAnimInstance() : nullptr;
        if (Anim && Recoil)
        {
            const float Duration = FMath::Max(0.05f, TriggerEventData->EventMagnitude);
            const float Rate = Recoil->GetPlayLength() / (Duration * FMath::Max(0.01f, Recoil->RateScale));
            Anim->Montage_Play(Recoil, FMath::Max(0.01f, Rate));
        }
        // State.Staggered persists independently of montage interruptions and missing assets.
        if (IsActive())
        {
            EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        }
        return;
    }
    if (!ActorInfo || !ActorInfo->AvatarActor.IsValid() || !IsValid(HitReactMontage))
    {
        UE_LOG(LogTemp, Warning, TEXT("Hit reaction ability is missing an avatar or montage."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    UAbilityTask_PlayMontageAndWait* MontageTask = CreatePlayback(HitReactMontage);

    if (!MontageTask)
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to create hit reaction montage task."));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    if (AACT_CharacterBase* Avatar = GetCombatAvatar())
    {
        Avatar->GetCombatInput()->ClearPendingPress();
        Avatar->GetAttackComponent()->ClearResumeWindow();
        Avatar->ConsumeMovementInputVector();
        if (AController* Controller = Avatar->GetController(); Controller && !Avatar->IsPlayerControlled())
        {
            Controller->StopMovement();
        }
        UCharacterMovementComponent* Movement = Avatar->GetCharacterMovement();
        if (Movement->IsMovingOnGround())
        {
            Movement->Velocity.X = 0.0f;
            Movement->Velocity.Y = 0.0f;
        }
    }

    MontageTask->OnCompleted.AddDynamic(this, &UACT_GameplayAbility_HitReact::HandleMontageCompleted);
    MontageTask->OnInterrupted.AddDynamic(this, &UACT_GameplayAbility_HitReact::HandleMontageInterrupted);
    MontageTask->OnCancelled.AddDynamic(this, &UACT_GameplayAbility_HitReact::HandleMontageInterrupted);
    MontageTask->ReadyForActivation();
}

void UACT_GameplayAbility_HitReact::HandleMontageCompleted()
{
    if (IsActive())
    {
        TWeakObjectPtr<AACT_CharacterBase> Avatar = GetCombatAvatar();
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
        if (Avatar.IsValid())
        {
            Avatar->GetCombatInput()->Flush();
        }
    }
}

void UACT_GameplayAbility_HitReact::HandleMontageInterrupted()
{
    if (IsActive())
    {
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
    }
}

void UACT_GameplayAbility_HitReact::PlayDeath(AACT_CharacterBase* Avatar, const FGameplayEventData& DeathData)
{
    USkeletalMeshComponent* Mesh = Avatar->GetMesh();
    if (bIgnorePawnCollisionOnDeath)
    {
        Avatar->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
        if (Mesh)
        {
            Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
        }
    }

    if (Avatar->GetNetMode() != NM_DedicatedServer)
    {
        FTransform Origin = Avatar->GetActorTransform();
        if (Mesh && !DeathEffectSocket.IsNone() && Mesh->DoesSocketExist(DeathEffectSocket))
        {
            Origin = Mesh->GetSocketTransform(DeathEffectSocket);
        }
        const FVector Position = Origin.TransformPosition(DeathEffectOffset);
        if (DeathEffect)
        {
            UNiagaraFunctionLibrary::SpawnSystemAtLocation(Avatar, DeathEffect.Get(), Position, Origin.Rotator());
        }
        if (DeathSound)
        {
            UGameplayStatics::PlaySoundAtLocation(Avatar, DeathSound.Get(), Position);
        }
    }

    // The terminal montage outlives the ability. Do not keep a GAS task waiting on a held pose.
    UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    const bool bPlaying = Anim && IsValid(DeathMontage.Get())
        && Anim->Montage_Play(DeathMontage.Get(), FMath::Max(0.1f, DeathPlayRate)) > 0.0f;
    if (bPlaying)
    {
        if (FAnimMontageInstance* Instance = Anim->GetActiveInstanceForMontage(DeathMontage.Get()))
        {
            Instance->bEnableAutoBlendOut = !bHoldDeathPose;
        }
    }
    else if (bRagdollIfMissingMontage && Mesh && Mesh->GetPhysicsAsset())
    {
        Avatar->GetCharacterMovement()->DisableMovement();
        Avatar->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
        // Switching profiles restores the preset's channel responses.
        Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
        if (bIgnorePawnCollisionOnDeath)
        {
            Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
        }
        Mesh->SetSimulatePhysics(true);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("%s: no playable death montage or ragdoll."), *GetNameSafe(Avatar));
    }

    OnDeathStarted(DeathData);
}
