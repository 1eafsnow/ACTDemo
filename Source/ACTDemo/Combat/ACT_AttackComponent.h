#pragma once

#include "CoreMinimal.h"
#include "TimerManager.h"
#include "Combo/ACT_ComboData.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "ACT_AttackComponent.generated.h"

class AACT_CharacterBase;
class AACT_Weapon;

/** Sent after an attack montage has started successfully. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACT_OnAttackStarted, const FACT_ComboNode&, AttackNode);

/** Sent when an active combo ends or is cancelled. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FACT_OnComboEnded);

UCLASS(BlueprintType, Blueprintable, ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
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

    TWeakObjectPtr<AACT_Weapon> ActiveHitWeapon;

public:
    void HandleAttackWindow(FGameplayTag Event);
    void SetHitWindow(bool bOpen);
    void CloseAttackWindows();

    /** Finds the entry attack and marks it as pending confirmation. */
    UFUNCTION(BlueprintCallable, Category = "Combo")
    bool StartCombo(UACT_ComboData* ComboData, FGameplayTag InputTag, FACT_ComboNode& OutAttackNode);

    /**
     * Resolves the next node while the combo input window is open.
     */
    UFUNCTION(BlueprintCallable, Category = "Combo")
    bool SubmitInput(FGameplayTag InputTag);

    UFUNCTION(BlueprintCallable, Category = "Combo")
    void OpenInputWindow();

    DECLARE_MULTICAST_DELEGATE_OneParam(FOnComboDecision, int32);
    FOnComboDecision OnComboDecision;
    bool QueueDirectedFollowUp(FGameplayTag InputTag, FVector Direction);

    UFUNCTION(BlueprintCallable, Category = "Combo")
    void CloseInputWindow();

    /** Consumes the queued node and returns the next attack pending confirmation. */
    UFUNCTION(BlueprintCallable, Category = "Combo")
    bool CommitTransition(FACT_ComboNode& OutAttackNode);

    /**
     * Accepts or rejects the currently pending attack.
     */
    UFUNCTION(BlueprintCallable, Category = "Combo")
    bool ConfirmAttack(bool bAccepted);

    /**
     * Clears combo state and broadcasts OnComboEnded once.
     */
    UFUNCTION(BlueprintCallable, Category = "Combo")
    void EndCombo();

    UFUNCTION(BlueprintPure, Category = "Combo")
    bool IsComboActive() const;

    // Bound only during the interruptible part of an attack.
    FSimpleDelegate OnRecoveryCancel;

    UFUNCTION(BlueprintPure, Category = "Combo")
    bool IsInputWindowOpen() const;

    UFUNCTION(BlueprintPure, Category = "Combo")
    FName GetCurrentNodeId() const;

    UPROPERTY(BlueprintAssignable, Category = "Combo")
    FACT_OnComboEnded OnComboEnded;

    /** Notifies listeners that the confirmed attack has started playing. */
    UFUNCTION(BlueprintCallable, Category = "Combo")
    void NotifyAttackStarted();

    UPROPERTY(BlueprintAssignable, Category = "Combo")
    FACT_OnAttackStarted OnAttackStarted;

    /** Saves the current combo node for a short time after movement or dodge cancellation. */
    void StartResumeWindow();

    /** Clears any saved combo continuation. */
    void ClearResumeWindow();

protected:
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // Time allowed to continue a combo after movement or dodge cancellation.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo", meta = (ClampMin = "0.0"))
    float ResumeWindowDuration = 0.5f;

private:
    const FACT_ComboNode* FindNode(FName NodeId) const;
    FName FindEntryNode(FGameplayTag InputTag) const;
    FName FindNextNode(FGameplayTag InputTag) const;
    void ResetState();

    UPROPERTY(Transient)
    TObjectPtr<UACT_ComboData> ActiveComboData = nullptr;

    FName CurrentNodeId = NAME_None;
    FName PendingNodeId = NAME_None;
    FName QueuedNodeId = NAME_None;
    bool bInputWindowOpen = false;
    bool bDecisionMade = false;
    int32 ConfirmedAttackCount = 0;

    UPROPERTY(Transient)
    TObjectPtr<UACT_ComboData> ResumeComboData = nullptr;

    FName ResumeNodeId = NAME_None;
    FTimerHandle ResumeTimerHandle;

};
