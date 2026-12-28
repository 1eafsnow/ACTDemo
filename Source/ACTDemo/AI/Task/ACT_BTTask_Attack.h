#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "ACT_BTTask_Attack.generated.h"

UCLASS()
class ACTDEMO_API UACT_BTTask_Attack : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UACT_BTTask_Attack();

protected:
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
    virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;

private:
    TWeakObjectPtr<class UAbilitySystemComponent> AttackASC;
    FDelegateHandle EndHandle;
};
