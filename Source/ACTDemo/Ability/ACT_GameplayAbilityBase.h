#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "ACT_GameplayAbilityBase.generated.h"

class AACT_CharacterBase;
class UAbilityTask_PlayMontageAndWait;
class UAbilityTask_WaitGameplayEvent;
class UAnimMontage;

UCLASS(Abstract)
class ACTDEMO_API UACT_GameplayAbilityBase : public UGameplayAbility
{
    GENERATED_BODY()

public:
    UACT_GameplayAbilityBase();

protected:
    AACT_CharacterBase* GetCombatAvatar() const;
    UAbilityTask_WaitGameplayEvent* WatchEvent(FGameplayTag Tag, bool bExact = true, bool bOnce = false);
    UAbilityTask_PlayMontageAndWait* CreatePlayback(UAnimMontage* Montage, FName Section = NAME_None);
};
