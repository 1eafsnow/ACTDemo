#include "Combat/ACT_AttackComponent.h"
#include "Combat/ACT_GameplayTags.h"
#include "Combat/ACT_CombatStateComponent.h"
#include "Engine/World.h"
#include "Debug/ACT_Debug.h"
#include "Weapon/ACT_EquipmentComponent.h"
#include "Weapon/ACT_Weapon.h"
#include "Character/ACT_CharacterBase.h"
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
    if (!OwnerCharacter || OwnerCharacter->GetCombatState()->IsLocked() || !AbilityTag.IsValid() || !InputTag.IsValid())
    {
        return false;
    }

    if (IsComboActive())
    {
        if (!SubmitInput(InputTag))
        {
            return false;
        }

        AttackDirection = Facing;

        const FGameplayTag EventTag = ACTTags::Event_Combo_Input;

        FGameplayEventData EventData;
        EventData.EventTag = EventTag;
        EventData.Instigator = OwnerCharacter;

        UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(OwnerCharacter, EventTag, EventData);
        return true;
    }

    if (!OwnerCharacter->GetCombatState()->CanAttack())
    {
        return false;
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

void UACT_AttackComponent::SetHitWindow(bool bOpen)
{
    if (!bOpen)
    {
        if (AACT_Weapon* Weapon = ActiveHitWeapon.Get())
        {
            Weapon->StopHitDetection();
        }
        ActiveHitWeapon.Reset();
        return;
    }

    const AACT_CharacterBase* Avatar = Cast<AACT_CharacterBase>(GetOwner());
    UACT_EquipmentComponent* Equipment = Avatar ? Avatar->GetEquipmentComponent() : nullptr;
    AACT_Weapon* Weapon = Equipment ? Equipment->GetEquippedWeapon() : nullptr;
    if (IsComboActive() && !ActiveHitWeapon.IsValid() && IsValid(Weapon))
    {
        ActiveHitWeapon = Weapon;
        Weapon->StartHitDetection();
    }
}

void UACT_AttackComponent::CloseAttackWindows()
{
    SetHitWindow(false);
    SetAttackTurnWindow(false);
    OnRecoveryCancel.Unbind();
}

bool UACT_AttackComponent::StartCombo(UACT_ComboData* ComboData, FGameplayTag InputTag, FACT_ComboNode& OutAttackNode)
{
    OutAttackNode = FACT_ComboNode();

    if (IsComboActive() || !IsValid(ComboData) || !InputTag.IsValid())
    {
        return false;
    }

    ActiveComboData = ComboData;

    FName EntryNodeId = NAME_None;

    if (ResumeComboData == ComboData && !ResumeNodeId.IsNone())
    {
        const FACT_ComboNode* ResumeNode = FindNode(ResumeNodeId);

        if (ResumeNode)
        {
            const FACT_ComboTransition* Transition = ResumeNode->Transitions.FindByPredicate([InputTag](const FACT_ComboTransition& Item) { return Item.InputTag == InputTag; });

            if (Transition)
            {
                EntryNodeId = Transition->NextNodeId;
            }
        }
    }

    ClearResumeWindow();

    if (EntryNodeId.IsNone())
    {
        EntryNodeId = FindEntryNode(InputTag);
    }

    const FACT_ComboNode* EntryNode = FindNode(EntryNodeId);

    if (!EntryNode || !EntryNode->Montage)
    {
        ResetState();
        return false;
    }

    PendingNodeId = EntryNodeId;
    OutAttackNode = *EntryNode;
    return true;
}

bool UACT_AttackComponent::SubmitInput(FGameplayTag InputTag)
{
    if (!IsComboActive() || !bInputWindowOpen || !PendingNodeId.IsNone() || !InputTag.IsValid())
    {
        return false;
    }

    const FName Next = FindNextNode(InputTag);
    const FACT_ComboNode* Node = FindNode(Next);
    if (!Node || !Node->Montage)
    {
        return false;
    }
    QueuedNodeId = Next;
    return true;
}

void UACT_AttackComponent::OpenInputWindow()
{
    if (!IsComboActive() || CurrentNodeId.IsNone() || !PendingNodeId.IsNone())
    {
        return;
    }

    bInputWindowOpen = true;
}

bool UACT_AttackComponent::QueueDirectedFollowUp(FGameplayTag InputTag, FVector Direction)
{
    if (!QueuedNodeId.IsNone() || !SubmitInput(InputTag))
    {
        return false;
    }
    AttackDirection = Direction.GetSafeNormal2D();
    return true;
}

void UACT_AttackComponent::CloseInputWindow()
{
    bInputWindowOpen = false;
    QueuedNodeId = NAME_None;
}

bool UACT_AttackComponent::CommitTransition(FACT_ComboNode& OutAttackNode)
{
    OutAttackNode = FACT_ComboNode();

    // Decide only when the ability allows a section change. No nested GAS input event.
    if (IsComboActive() && bInputWindowOpen && PendingNodeId.IsNone() && QueuedNodeId.IsNone()
        && !bDecisionMade && OnComboDecision.IsBound())
    {
        bDecisionMade = true;
        OnComboDecision.Broadcast(ConfirmedAttackCount);
    }

    if (!IsComboActive() || !bInputWindowOpen || QueuedNodeId.IsNone() || !PendingNodeId.IsNone())
    {
        return false;
    }

    const FName NextNodeId = QueuedNodeId;

    QueuedNodeId = NAME_None;
    bInputWindowOpen = false;

    const FACT_ComboNode* NextNode = FindNode(NextNodeId);

    if (!NextNode || !NextNode->Montage)
    {
        return false;
    }

    PendingNodeId = NextNodeId;
    OutAttackNode = *NextNode;
    return true;
}

bool UACT_AttackComponent::ConfirmAttack(bool bAccepted)
{
    if (!IsComboActive() || PendingNodeId.IsNone())
    {
        return false;
    }

    if (!bAccepted)
    {
        EndCombo();
        return false;
    }

    ++ConfirmedAttackCount;
    bDecisionMade = false;
    CurrentNodeId = PendingNodeId;
    const APawn* Unit = Cast<APawn>(GetOwner());
    if (Unit && !Unit->IsPlayerControlled())
    {
        const bool bBound = OnComboDecision.IsBound();
        const FName NextLight = FindNextNode(ACTTags::Input_Attack_Light);
        UE_LOG(LogTemp, Display, TEXT("[AICombo] confirmed owner=%s component=%s hit=%d node=%s nextLight=%s bound=%d"),
            *GetNameSafe(Unit), *GetName(), ConfirmedAttackCount, *CurrentNodeId.ToString(), *NextLight.ToString(), bBound);
        ACTDebug::Screen(FString::Printf(TEXT("[AICombo] %s -> %s bound=%d"), *CurrentNodeId.ToString(), *NextLight.ToString(), bBound), 73104, 2.0f);
        if (!bBound)
        {
            UE_LOG(LogTemp, Warning, TEXT("[AICombo] No controller listener on %s"), *GetNameSafe(Unit));
        }
    }
    PendingNodeId = NAME_None;
    QueuedNodeId = NAME_None;
    bInputWindowOpen = false;
    return true;
}

void UACT_AttackComponent::EndCombo()
{
    if (!IsComboActive())
    {
        return;
    }

    const APawn* Unit = Cast<APawn>(GetOwner());
    if (!bDecisionMade && Unit && !Unit->IsPlayerControlled())
    {
        UE_LOG(LogTemp, Display, TEXT("[AICombo] %s node=%s ended before decision. Check interruption and transition notifies."),
            *GetNameSafe(GetOwner()), *CurrentNodeId.ToString());
    }
    CloseAttackWindows();
    ResetState();
    OnComboEnded.Broadcast();
}

bool UACT_AttackComponent::IsComboActive() const
{
    return ActiveComboData != nullptr;
}

bool UACT_AttackComponent::IsInputWindowOpen() const
{
    return bInputWindowOpen;
}

FName UACT_AttackComponent::GetCurrentNodeId() const
{
    return CurrentNodeId;
}

void UACT_AttackComponent::NotifyAttackStarted()
{
    const FACT_ComboNode* CurrentNode = FindNode(CurrentNodeId);

    if (CurrentNode)
    {
        OnAttackStarted.Broadcast(*CurrentNode);
    }
}

void UACT_AttackComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    CloseAttackWindows();
    ClearResumeWindow();
    ResetState();
    Super::EndPlay(EndPlayReason);
}

const FACT_ComboNode* UACT_AttackComponent::FindNode(FName NodeId) const
{
    if (!ActiveComboData || NodeId.IsNone())
    {
        return nullptr;
    }

    return ActiveComboData->Nodes.FindByPredicate([NodeId](const FACT_ComboNode& Node) { return Node.NodeId == NodeId; });
}

FName UACT_AttackComponent::FindEntryNode(FGameplayTag InputTag) const
{
    if (!ActiveComboData)
    {
        return NAME_None;
    }

    const FACT_ComboEntry* Entry = ActiveComboData->EntryPoints.FindByPredicate([InputTag](const FACT_ComboEntry& Item) { return Item.InputTag == InputTag; });

    return Entry ? Entry->NodeId : NAME_None;
}

FName UACT_AttackComponent::FindNextNode(FGameplayTag InputTag) const
{
    const FACT_ComboNode* CurrentNode = FindNode(CurrentNodeId);

    if (!CurrentNode)
    {
        return NAME_None;
    }

    const FACT_ComboTransition* Transition = CurrentNode->Transitions.FindByPredicate([InputTag](const FACT_ComboTransition& Item) { return Item.InputTag == InputTag; });

    return Transition ? Transition->NextNodeId : NAME_None;
}

void UACT_AttackComponent::ResetState()
{
    ConfirmedAttackCount = 0;
    bDecisionMade = false;
    ActiveComboData = nullptr;
    CurrentNodeId = NAME_None;
    PendingNodeId = NAME_None;
    QueuedNodeId = NAME_None;
    bInputWindowOpen = false;
}

void UACT_AttackComponent::StartResumeWindow()
{
    ClearResumeWindow();

    if (!IsComboActive() || CurrentNodeId.IsNone() || ResumeWindowDuration <= 0.0f || !GetWorld())
    {
        return;
    }

    ResumeComboData = ActiveComboData;
    ResumeNodeId = CurrentNodeId;

    GetWorld()->GetTimerManager().SetTimer(ResumeTimerHandle, this, &UACT_AttackComponent::ClearResumeWindow, ResumeWindowDuration, false);
}

void UACT_AttackComponent::ClearResumeWindow()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(ResumeTimerHandle);
    }

    ResumeComboData = nullptr;
    ResumeNodeId = NAME_None;
}

void UACT_AttackComponent::HandleAttackWindow(FGameplayTag Event)
{
    if (Event == ACTTags::Event_Attack_TurnWindow_Open || Event == ACTTags::Event_Attack_TurnWindow_Close)
    {
        SetAttackTurnWindow(Event == ACTTags::Event_Attack_TurnWindow_Open);
    }
    else if (Event == ACTTags::Event_Attack_HitWindow_Open || Event == ACTTags::Event_Attack_HitWindow_Close)
    {
        SetHitWindow(Event == ACTTags::Event_Attack_HitWindow_Open);
    }
}
