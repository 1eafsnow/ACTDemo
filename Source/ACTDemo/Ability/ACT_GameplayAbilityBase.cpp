#include "Ability/ACT_GameplayAbilityBase.h"
#include "Character/ACT_CharacterBase.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"

UACT_GameplayAbilityBase::UACT_GameplayAbilityBase()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

AACT_CharacterBase* UACT_GameplayAbilityBase::GetCombatAvatar() const
{
    return Cast<AACT_CharacterBase>(GetAvatarActorFromActorInfo());
}

UAbilityTask_WaitGameplayEvent* UACT_GameplayAbilityBase::WatchEvent(FGameplayTag Tag, bool bExact, bool bOnce)
{
    return UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, Tag, nullptr, bOnce, bExact);
}

UAbilityTask_PlayMontageAndWait* UACT_GameplayAbilityBase::CreatePlayback(UAnimMontage* Montage, FName Section)
{
    return UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, Montage, 1.0f, Section, true);
}
