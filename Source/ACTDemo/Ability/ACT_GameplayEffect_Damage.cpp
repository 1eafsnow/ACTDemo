#include "Ability/ACT_GameplayEffect_Damage.h"
#include "Combat/ACT_GameplayTags.h"
#include "Ability/ACT_AttributeSet.h"

UACT_GameplayEffect_Damage::UACT_GameplayEffect_Damage()
{
    DurationPolicy = EGameplayEffectDurationType::Instant;
    FGameplayModifierInfo Modifier;
    Modifier.Attribute = UACT_AttributeSet::GetHealthAttribute();
    Modifier.ModifierOp = EGameplayModOp::Additive;
    FSetByCallerFloat Damage;
    Damage.DataTag = ACTTags::Data_Damage;
    Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Damage);
    Modifiers.Add(Modifier);
}
