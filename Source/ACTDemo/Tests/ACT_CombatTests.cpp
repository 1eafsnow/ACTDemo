#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimMontage.h"
#include "Combat/ACT_AttackComponent.h"
#include "Combat/ACT_GameplayTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACTComboQueueTest, "ACTDemo.Combat.ComboQueue",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FACTComboQueueTest::RunTest(const FString& Parameters)
{
    UACT_AttackComponent* Attack = NewObject<UACT_AttackComponent>();
    UACT_ComboData* Data = NewObject<UACT_ComboData>();
    UAnimMontage* Montage = NewObject<UAnimMontage>();
    const FGameplayTag Light = ACTTags::Input_Attack_Light;

    FACT_ComboEntry& Entry = Data->EntryPoints.AddDefaulted_GetRef();
    Entry.InputTag = Light;
    Entry.NodeId = TEXT("First");
    FACT_ComboNode& First = Data->Nodes.AddDefaulted_GetRef();
    First.NodeId = Entry.NodeId;
    First.Montage = Montage;
    FACT_ComboTransition& Link = First.Transitions.AddDefaulted_GetRef();
    Link.InputTag = Light;
    Link.NextNodeId = TEXT("Second");
    FACT_ComboNode& Second = Data->Nodes.AddDefaulted_GetRef();
    Second.NodeId = TEXT("Second");
    Second.Montage = Montage;

    FACT_ComboNode Next;
    TestTrue(TEXT("Start"), Attack->StartCombo(Data, Light, Next));
    TestTrue(TEXT("Confirm first"), Attack->ConfirmAttack(true));
    TestFalse(TEXT("Closed window"), Attack->SubmitInput(Light));
    Attack->OpenInputWindow();
    TestTrue(TEXT("Queue valid node"), Attack->SubmitInput(Light));
    Attack->CloseInputWindow();
    Attack->OpenInputWindow();
    TestFalse(TEXT("Close clears queue"), Attack->CommitTransition(Next));
    TestTrue(TEXT("Resubmit"), Attack->SubmitInput(Light));
    TestTrue(TEXT("Commit once"), Attack->CommitTransition(Next));
    TestEqual(TEXT("Resolved destination"), Next.NodeId, FName(TEXT("Second")));
    TestFalse(TEXT("Cannot commit twice"), Attack->CommitTransition(Next));
    TestTrue(TEXT("Confirm second"), Attack->ConfirmAttack(true));
    Attack->OpenInputWindow();
    TestFalse(TEXT("No outgoing link"), Attack->SubmitInput(Light));
    Attack->EndCombo();
    TestFalse(TEXT("End clears state"), Attack->IsComboActive());
    return true;
}

#endif
