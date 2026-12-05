#pragma once

#include "types.h"

enum CharacterStatsRow
{
    CHARACTER_STATS_ROW_EXPERIENCE = 0,
    CHARACTER_STATS_ROW_NEXT_LEVEL = 1,
    CHARACTER_STATS_ROW_HP = 2,
    CHARACTER_STATS_ROW_SPIRIT = 3,
    CHARACTER_STATS_ROW_DAMAGE = 4,
    CHARACTER_STATS_ROW_MELEE_ARMOR = 5,
    CHARACTER_STATS_ROW_MISSILE_ARMOR = 6,
    CHARACTER_STATS_ROW_TO_HIT = 7,
    CHARACTER_STATS_ROW_DODGE = 8,
    CHARACTER_STATS_ROW_BLOCK = 9,
};

enum CharacterStatsArg
{
    CHARACTER_STATS_ARG_SELECTED_ATTRIBUTE = 1,
    CHARACTER_STATS_ARG_CAN_SPEND_POINTS = 2,
    CHARACTER_STATS_ARG_INPUT_REPEAT_TIMER = 4,
};

// Scene 0x0e: character stats screen.
void scene_characterStats_enter(void);
void scene_characterStats_tick(void);
void scene_characterStats_exit(void);
void scene_characterStats_draw(u8 playerIndex);
void scene_characterStats_drawValue(s32 row);
