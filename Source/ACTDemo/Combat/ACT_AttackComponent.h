#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "ACT_AttackComponent.generated.h"

class AACT_CharacterBase;

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTDEMO_API UACT_AttackComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UACT_AttackComponent();

    UFUNCTION(BlueprintCallable, Category = "Combat")
    bool RequestLightAttack(FGameplayTag AbilityTag, FGameplayTag InputTag);

    bool RequestLightAttackInDirection(FGameplayTag AbilityTag, FGameplayTag InputTag, FVector Direction);

    UFUNCTION(BlueprintCallable, Category = "Combat|Rotation")
    void SetAttackTurnWindow(bool bOpen);

    UFUNCTION(BlueprintPure, Category = "Combat|Rotation")
    bool IsAttackTurnWindowOpen() const { return bAttackTurnWindowOpen; }

protected:
    // Controls how quickly the character turns during attack startup.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Rotation", meta = (ClampMin = "0.0"))
    float AttackTurnSpeed = 12.0f;

private:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    FVector AttackDirection = FVector::ZeroVector;
    bool bAttackTurnWindowOpen = false;
};
