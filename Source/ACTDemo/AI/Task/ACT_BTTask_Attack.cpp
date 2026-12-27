#include "AI/Task/ACT_BTTask_Attack.h"
#include "Ability/ACT_GameplayAbility_Combo.h"
#include "AbilitySystemComponent.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Character/ACT_CharacterBase.h"
#include "Controller/ACT_AIController.h"

UACT_BTTask_Attack::UACT_BTTask_Attack()
{
    NodeName = TEXT("ACT Attack");
    bCreateNodeInstance = true;
    bNotifyTaskFinished = true;
}

EBTNodeResult::Type UACT_BTTask_Attack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    AACT_AIController* AI = Cast<AACT_AIController>(OwnerComp.GetAIOwner());
    AACT_CharacterBase* Unit = AI ? Cast<AACT_CharacterBase>(AI->GetPawn()) : nullptr;
    if (!Unit || !Unit->GetAbilitySystemComponent() || !AI->TryAttackTarget())
    {
        return EBTNodeResult::Failed;
    }

    AttackASC = Unit->GetAbilitySystemComponent();
    TWeakObjectPtr<UBehaviorTreeComponent> Tree = &OwnerComp;
    EndHandle = AttackASC->OnAbilityEnded.AddWeakLambda(this, [this, Tree](const FAbilityEndedData& Data)
    {
        if (Tree.IsValid() && Cast<UACT_GameplayAbility_Combo>(Data.AbilityThatEnded))
        {
            FinishLatentTask(*Tree.Get(), Data.bWasCancelled ? EBTNodeResult::Failed : EBTNodeResult::Succeeded);
        }
    });
    return EBTNodeResult::InProgress;
}

void UACT_BTTask_Attack::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
    if (AttackASC.IsValid())
    {
        AttackASC->OnAbilityEnded.Remove(EndHandle);
    }
    EndHandle.Reset();
    AttackASC.Reset();
    Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);
}
