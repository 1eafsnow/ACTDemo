#include "Ability/ACT_GameplayEffect_Damage.h"
#include "Ability/ACT_AttributeSet.h"

UACT_GameplayEffect_Damage::UACT_GameplayEffect_Damage()
{
    DurationPolicy = EGameplayEffectDurationType::Instant;
    FGameplayModifierInfo Modifier;
    Modifier.Attribute = UACT_AttributeSet::GetHealthAttribute();
    Modifier.ModifierOp = EGameplayModOp::Additive;
    FSetByCallerFloat Damage;
    Damage.DataTag = FGameplayTag::RequestGameplayTag(TEXT("Data.Damage"));
    Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Damage);
    Modifiers.Add(Modifier);
}
