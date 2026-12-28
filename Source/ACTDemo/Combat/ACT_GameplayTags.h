#pragma once

#include "NativeGameplayTags.h"

namespace ACTTags
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Block_Perfect);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Block_Perfect_Recover);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Staggered);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Staggered_PerfectBlock);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Death);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Attack_Combo);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Defend);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Dodge);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_HitReact);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Damage);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Attack);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Attack_HitWindow_Close);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Attack_HitWindow_Open);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Attack_TurnWindow_Close);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Attack_TurnWindow_Open);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Block_React);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Cancel);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Cancel_Attack_Close);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Cancel_Attack_Open);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Cancel_Defend_Close);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Cancel_Defend_Open);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Cancel_Dodge_Close);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Cancel_Dodge_Open);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Cancel_Move_Close);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Cancel_Move_Open);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo_Input);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo_Transition);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo_Window_Close);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Combo_Window_Open);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Defend_Release);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dodge_Invincible);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dodge_Invincible_Close);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dodge_Invincible_Open);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Dodge_Recovery);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Hit_React);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Move_Input);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Attack_Light);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Attacking);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Blocking);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Defending);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dodging);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_HitReacting);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Invincible);
}
