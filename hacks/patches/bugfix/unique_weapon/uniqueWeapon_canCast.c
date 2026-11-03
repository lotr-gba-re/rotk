#include "actor.h"
#include "game.h"
#include "item.h"
#include "mission.h"
#include "player.h"
#include "skill.h"
#include "variables.h"

/**
 * Allow unique weapons in the corresponding active-skill requirements.
 *
 * REPLACES (whole function): skill_active_canCast @0x08043484.
 */
bool32 uniqueWeapon_canCast(u8 playerIndex, u8 activeSkillIndex)
{
    Actor *actor = PLAYER(playerIndex).ownerActor;
    u8 actionState = actor->actionState;
    ItemType offhandType = PLAYER(playerIndex).inventory.slots.offhand.d.itemType;
    ItemType mainHandType = PLAYER(playerIndex).inventory.slots.mainhand.d.itemType;
    u16 actionFlag = 1u << activeSkillIndex;
    s8 learnedLevel;

    if (activeSkillIndex == ACTIVE_SKILL_HERBAL_HEALING &&
        PLAYER(playerIndex).kingsfoilHerbs.fresh == 0 &&
        PLAYER(playerIndex).kingsfoilHerbs.dried == 0)
    {
        return FALSE;
    }
    if (activeSkillIndex == ACTIVE_SKILL_HERBAL_HEALING)
    {
        return TRUE;
    }

    learnedLevel = PLAYER(playerIndex).activeSkillLevels[activeSkillIndex];
    if (learnedLevel == 0)
    {
        return FALSE;
    }
    if (PLAYER(playerIndex).currentSpirit <
            PLAYER_ACTIVE_SKILL(playerIndex, activeSkillIndex).spiritCost &&
        !(g_GameFlags.p & GAME_FLAG_2))
    {
        return FALSE;
    }
    if (actionState == ACTOR_STATE_LEGOLAS_OVERDRAW)
    {
        return FALSE;
    }

    switch (actionState)
    {
    case ACTOR_STATE_ACTIVE_SKILL_CAST_RECOVERY:
    case ACTOR_STATE_UNKNOWN_22:
    case ACTOR_STATE_ACTIVE_SKILL_CAST:
    case ACTOR_STATE_UNKNOWN_30:
    case ACTOR_STATE_KNOCKED_DOWN:
    case ACTOR_STATE_ACTIVE_SKILL_CAST_ANIMATION:
        return FALSE;
    default:
        if (actor->as.combat.actionStateFlags & actionFlag)
        {
            return FALSE;
        }
    }

    switch (PLAYER(playerIndex).heroId)
    {
    case HERO_ID_FRODO:
    case HERO_ID_SAM:
        switch (activeSkillIndex)
        {
        case ACTIVE_SKILL_FRODO_KNIFE_TOSS:
            if (mainHandType != ITEM_TYPE_EMPTY)
            {
                break;
            }
            return FALSE;
        case ACTIVE_SKILL_FRODO_SNARE: {
            const Player *player = &PLAYER(playerIndex);
            const u8 *skillLevel = &player->activeSkillLevels[ACTIVE_SKILL_FRODO_SNARE];
            u8 snareCount = actor->as.combat.comboState[0];
            s16 maxSnares =
                skill_active_getLeveledValue(playerIndex, ACTIVE_SKILL_FRODO_SNARE, 1, *skillLevel);
            if (snareCount < maxSnares)
            {
                break;
            }
            return FALSE;
        }
        case ACTIVE_SKILL_FRODO_THE_ONE_RING:
            if (PLAYER(playerIndex).heroId != HERO_ID_FRODO ||
                g_CurrentMissionId != MISSION_CRACK_OF_DOOM_EDGE_OF_VOLCANO ||
                g_MissionVariant != 7)
            {
                break;
            }
            return FALSE;
        case ACTIVE_SKILL_FRODO_RINGS_PERSUASION:
            if (PLAYER(playerIndex).heroId != HERO_ID_FRODO ||
                g_CurrentMissionId != MISSION_CRACK_OF_DOOM_EDGE_OF_VOLCANO ||
                g_MissionVariant != 7)
            {
                break;
            }
            return FALSE;
        default:
            return TRUE;
        }
        break;
    case HERO_ID_LEGOLAS:
        switch (activeSkillIndex)
        {
        case ACTIVE_SKILL_LEGOLAS_FRIEND_OF_MIRKWOOD:
            if (actor->as.combat.comboState[0] == 0)
            {
                break;
            }
            return FALSE;
        case ACTIVE_SKILL_LEGOLAS_SPREAD_FIRE:
            if (mainHandType != ITEM_TYPE_EMPTY)
            {
                break;
            }
            return FALSE;
        case ACTIVE_SKILL_LEGOLAS_WHITE_KNIVES:
            if (PLAYER(playerIndex).inventory.slots.backpack_0.d.itemType == ITEM_TYPE_KNIFE)
            {
                break;
            }
            return FALSE;
        default:
            return TRUE;
        }
        break;
    case HERO_ID_ARAGORN:
        switch (activeSkillIndex)
        {
        case ACTIVE_SKILL_ARAGORN_SWEEP:
        case ACTIVE_SKILL_ARAGORN_SWORD_THROW:
            if (mainHandType != ITEM_TYPE_EMPTY)
            {
                break;
            }
            return FALSE;
        case ACTIVE_SKILL_ARAGORN_CALL_OF_THE_DEAD:
            if (actor->as.combat.comboState[0] == 0)
            {
                break;
            }
            return FALSE;
        default:
            return TRUE;
        }
        break;
    case HERO_ID_GANDALF:
        if (activeSkillIndex != ACTIVE_SKILL_GANDALF_SWORD_OF_POWER)
        {
            if (activeSkillIndex == ACTIVE_SKILL_GANDALF_LIGHTSTRIKE)
            {
                // CHANGE START: Check for staff family to include unique staves
                Item offhand = PLAYER(playerIndex).inventory.slots.offhand;
                if (offhand.d.itemType != ITEM_TYPE_EMPTY &&
                    ITEM_BASE_METADATA(offhand).flags.d.familyStaff)
                // CHANGE END
                {
                    break;
                }
            }
            else
            {
                return TRUE;
            }
        }
        else
        {
            // CHANGE START: Check for sword to include unique swords.
            Item mainHand = PLAYER(playerIndex).inventory.slots.mainhand;
            if (mainHand.d.itemType != ITEM_TYPE_EMPTY &&
                ITEM_BASE_METADATA(mainHand).flags.d.familySword)
            // CHANGE END
            {
                break;
            }
        }
        return FALSE;
    case HERO_ID_EOWYN:
        switch (activeSkillIndex)
        {
        case ACTIVE_SKILL_EOWYN_DOUBLE_STRIKE:
            if (mainHandType != ITEM_TYPE_EMPTY)
            {
                break;
            }
            return FALSE;
        case ACTIVE_SKILL_EOWYN_SHIELD_BASH:
            if (offhandType == ITEM_TYPE_SHIELD)
            {
                break;
            }
            return FALSE;
        default:
            return TRUE;
        }
        break;
    case HERO_ID_SMEAGOL:
    default:
        return TRUE;
    case HERO_ID_GIMLI:
        switch (activeSkillIndex)
        {
        case ACTIVE_SKILL_GIMLI_AXE_THROW:
            if (mainHandType != ITEM_TYPE_EMPTY)
            {
                break;
            }
            return FALSE;
        case ACTIVE_SKILL_GIMLI_WHIRLING_ATTACK:
            if (mainHandType != ITEM_TYPE_EMPTY)
            {
                break;
            }
            return FALSE;
        default:
            return TRUE;
        }
        break;
    }
    return TRUE;
}
