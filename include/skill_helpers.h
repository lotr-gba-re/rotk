#pragma once

#include "hud.h"
#include "player.h"
#include "skill.h"
#include "variables.h"

/** Remove a passive skill's stat contribution. */
static inline void skill_passive_subtractStat(u8 playerIndex, u8 statIndex, s32 value)
{
    s16 delta = -value;
    skill_passive_addStat(playerIndex, statIndex, delta);
}

static inline void skill_revealSkillPanel(u8 playerIndex)
{
    PLAYER_HUD(playerIndex).skillPanelTimer = 0;
    PLAYER_HUD(playerIndex).skillPanelFrame = 0;
    PLAYER_HUD(playerIndex).skillPanelState = HUD_SKILL_PANEL_REVEALING;
}

// HACK: The inline boundary keeps count-up loops from becoming down-counters.
static inline void skill_addTemporaryActiveLevel(u8 playerIndex, s32 row)
{
    PLAYER(playerIndex).activeSkillLevels[row]++;
}

// Search the player's nine passive-skill slots for an id.
static inline u8 skill_findSlot(u8 playerIndex, u8 passiveSkillId)
{
    s32 slot;

    for (slot = 0; slot < HERO_PASSIVE_SKILL_COUNT; slot++)
    {
        if (PLAYER(playerIndex).passiveSkillIds[slot] == passiveSkillId)
        {
            return slot;
        }
    }

    return PASSIVE_SKILL_SLOT_NONE;
}

static inline u32 skill_findEnabledSkill(u8 playerIndex, u32 selected, u32 maxAttempts)
{
    u32 attempts;
    u32 lastSkill = ACTIVE_SKILL_HERBAL_HEALING;

    for (attempts = 0; attempts < maxAttempts; attempts++)
    {
        if ((s8)PLAYER(playerIndex).activeSkillLevels[selected] != 0 &&
            skill_active_hasLevels(playerIndex, selected) &&
            PLAYER(playerIndex).activeSkillCycleEnabled[selected] != 0)
        {
            break;
        }
        if (selected >= lastSkill)
        {
            selected = 0;
        }
        else
        {
            selected++;
        }
    }
    if (attempts == maxAttempts)
    {
        selected = ACTIVE_SKILL_NONE;
    }
    return selected;
}

// HACK: The inline boundary keeps count-up loops from becoming down-counters.
static inline void skill_removeTemporaryActiveLevel(u8 playerIndex, s32 row)
{
    PLAYER(playerIndex).activeSkillLevels[row]--;
}
