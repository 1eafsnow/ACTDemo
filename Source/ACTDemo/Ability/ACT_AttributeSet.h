// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "ACT_AttributeSet.generated.h"

#define ACT_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * Basic character attributes.
 */
UCLASS()
class ACTDEMO_API UACT_AttributeSet : public UAttributeSet
{
	GENERATED_BODY()
	
public:
    UACT_AttributeSet();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
    FGameplayAttributeData Health;
    ACT_ATTRIBUTE_ACCESSORS(UACT_AttributeSet, Health)

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
    FGameplayAttributeData MaxHealth;
    ACT_ATTRIBUTE_ACCESSORS(UACT_AttributeSet, MaxHealth)

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
    FGameplayAttributeData Stamina;
    ACT_ATTRIBUTE_ACCESSORS(UACT_AttributeSet, Stamina)

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
    FGameplayAttributeData MaxStamina;
    ACT_ATTRIBUTE_ACCESSORS(UACT_AttributeSet, MaxStamina)

    virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;
    virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
    virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;
};
