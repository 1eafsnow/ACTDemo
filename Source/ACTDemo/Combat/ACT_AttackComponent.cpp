#include "Combat/ACT_AttackComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "Combo/ACT_ComboComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/GameplayAbilityTypes.h"

UACT_AttackComponent::UACT_AttackComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

bool UACT_AttackComponent::RequestLightAttack(FGameplayTag AbilityTag, FGameplayTag InputTag)
{
    AACT_CharacterBase* OwnerCharacter = Cast<AACT_CharacterBase>(GetOwner());
    return OwnerCharacter && RequestLightAttackInDirection(AbilityTag, InputTag, OwnerCharacter->GetMoveIntent());
}

bool UACT_AttackComponent::RequestLightAttackInDirection(FGameplayTag AbilityTag, FGameplayTag InputTag, FVector Direction)
{
    AACT_CharacterBase* OwnerCharacter = Cast<AACT_CharacterBase>(GetOwner());
    const FVector Facing = Direction.IsNearlyZero() && OwnerCharacter ? OwnerCharacter->GetActorForwardVector().GetSafeNormal2D() : Direction.GetSafeNormal2D();
    UACT_ComboComponent* ComboComponent = OwnerCharacter ? OwnerCharacter->FindComponentByClass<UACT_ComboComponent>() : nullptr;
    if (!ComboComponent || !AbilityTag.IsValid() || !InputTag.IsValid())
    {
        return false;
    }

    if (ComboComponent->IsComboActive())
    {
        if (!ComboComponent->SubmitInput(InputTag))
        {
            return false;
        }

        AttackDirection = Facing;

        const FGameplayTag EventTag = FGameplayTag::RequestGameplayTag(TEXT("Event.Combo.Input"));

        FGameplayEventData EventData;
        EventData.EventTag = EventTag;
        EventData.Instigator = OwnerCharacter;

        UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(OwnerCharacter, EventTag, EventData);
        return true;
    }

    AttackDirection = Facing;
    return OwnerCharacter->TryActivateAbilityByTag(AbilityTag);
}

void UACT_AttackComponent::SetAttackTurnWindow(bool bOpen)
{
    bAttackTurnWindowOpen = bOpen;
    SetComponentTickEnabled(bOpen);
}

void UACT_AttackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    AACT_CharacterBase* OwnerCharacter = Cast<AACT_CharacterBase>(GetOwner());
    if (!OwnerCharacter || !bAttackTurnWindowOpen || OwnerCharacter->IsTargetLocked() || AttackDirection.IsNearlyZero())
    {
        return;
    }

    const FRotator TargetRotation(0.0f, AttackDirection.Rotation().Yaw, 0.0f);
    OwnerCharacter->SetActorRotation(FMath::RInterpTo(OwnerCharacter->GetActorRotation(), TargetRotation, DeltaTime, AttackTurnSpeed));
}
