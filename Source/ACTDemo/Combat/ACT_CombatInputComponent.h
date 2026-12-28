#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "ACT_CombatInputComponent.generated.h"

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class ACTDEMO_API UACT_CombatInputComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UACT_CombatInputComponent();

    void PressAttack(FGameplayTag Ability, FGameplayTag Input);
    void PressDodge(FGameplayTag Ability);
    void ReleaseDodge() { bDodgeHeld = false; }
    void SetDefenseHeld(bool bHeld);
    bool IsDefenseHeld() const { return bDefenseHeld; }
    bool IsPerfectBlockReady(float Window) const;
    void ConsumePerfectBlock() { bPerfectBlockArmed = false; }
    bool Flush(bool bDodgeOnly = false);
    void ClearPendingPress();
    void ResetInput();

private:
    UPROPERTY(EditAnywhere, Category = "Combat|Buffer", meta = (ClampMin = "0.0", Units = "s"))
    float AttackBufferSeconds = 0.18f;

    UPROPERTY(EditAnywhere, Category = "Combat|Buffer", meta = (ClampMin = "0.0", Units = "s"))
    float DodgeBufferSeconds = 0.15f;

    // One pending press. Held defense resumes only after higher priority requests.
    FGameplayTag PendingAbility;
    FGameplayTag AttackInput;
    double ExpiresAt = 0.0;
    bool bDodgeHeld = false;
    bool bDefenseHeld = false;
    bool bPerfectBlockArmed = false;
    double DefensePressedAt = 0.0;
    bool bDispatching = false;
};
