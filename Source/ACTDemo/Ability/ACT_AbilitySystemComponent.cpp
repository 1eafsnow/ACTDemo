// Fill out your copyright notice in the Description page of Project Settings.

#include "Ability/ACT_AbilitySystemComponent.h"
#include "Combat/ACT_GameplayTags.h"
#include "Abilities/GameplayAbility.h"
#include "GameFramework/Actor.h"

UACT_AbilitySystemComponent::UACT_AbilitySystemComponent()
{
}
void UACT_AbilitySystemComponent::GrantDefaults(const TArray<TSubclassOf<UGameplayAbility>>& Classes)
{
    if (bDefaultsGranted || !GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }
    bDefaultsGranted = true;
    for (const TSubclassOf<UGameplayAbility>& AbilityClass : Classes)
    {
        if (AbilityClass)
        {
            GiveAbility(FGameplayAbilitySpec(AbilityClass, 1));
        }
    }
}

bool UACT_AbilitySystemComponent::ActivateCombatAbility(FGameplayTag Tag)
{
    return Tag.IsValid() && !HasMatchingGameplayTag(ACTTags::State_Dead)
        && TryActivateAbilitiesByTag(FGameplayTagContainer(Tag));
}
