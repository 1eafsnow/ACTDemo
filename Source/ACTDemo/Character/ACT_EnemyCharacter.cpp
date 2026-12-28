#include "Character/ACT_EnemyCharacter.h"
#include "Controller/ACT_AIController.h"
#include "AI/ACT_AICombatComponent.h"

AACT_EnemyCharacter::AACT_EnemyCharacter()
{
    AICombat = CreateDefaultSubobject<UACT_AICombatComponent>(TEXT("AICombat"));
    AIControllerClass = AACT_AIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}
