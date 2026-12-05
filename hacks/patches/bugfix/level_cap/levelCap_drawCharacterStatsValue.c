#include "combat.h"
#include "font.h"
#include "gfx.h"
#include "player.h"
#include "scene/characterStats.h"
#include "text.h"
#include "variables.h"

#include "level_cap.h"

/**
 * Draw a character-stat label and its current value for the active player.
 *
 * REPLACES (whole function): scene_characterStats_drawValue @0x08027d18.
 */
void levelCap_drawCharacterStatsValue(s32 row)
{
    u32 experience = 0;
    u16 value = 0;
    char *text;
    char buffer[16];
    s32 tile;
    s32 y;
    s32 x;
    s32 number;
    u32 playerIndex;

    font_setStyle(FONT_STYLE_8PX_B, 3, 0);
    tile = row * 15 + 61;
    y = row * 8 + 16;
    text = text_getString(TEXT_ID_CHARACTER_STATS_ROW_LABEL_BASE + row);
    tile = font_drawString(tile, 2, y, text, 0);
    x = 100;

    switch (row)
    {
    case CHARACTER_STATS_ROW_EXPERIENCE: {
        s32 i;
        if (ACTIVE_PLAYER.level != 0)
        {
            for (i = 0; i < ACTIVE_PLAYER.level; i++)
            {
                experience += XpThresholds[i];
            }
        }
        experience += ACTIVE_PLAYER.experience;
        text = text_formatInt(experience, buffer);
        break;
    }
    case CHARACTER_STATS_ROW_NEXT_LEVEL: {
        Player *player = &ACTIVE_PLAYER;
        u8 *levelPtr = &player->level;
        // CHANGE START: Show the remaining XP at displayed level 51.
        if (*levelPtr < LEVEL_CAP_MAX_LEVEL_INDEX)
        // CHANGE END
        {
            experience = XpThresholds[*levelPtr];
            experience -= ACTIVE_PLAYER.experience;
            text = text_formatInt(experience, buffer);
        }
        else
        {
            text = text_getString(TEXT_ID_N_A);
        }
        break;
    }
    case CHARACTER_STATS_ROW_HP: {
        if (ACTIVE_PLAYER.currentHp >= 0)
        {
            text = text_formatInt(ACTIVE_PLAYER.currentHp, buffer);
        }
        else
        {
            text = text_formatInt(0, buffer);
        }
        font_setTemplateArg0(text);
        number = ACTIVE_PLAYER.stats[STAT_MAX_HP];
        text = text_formatInt(number, buffer);
        font_setTemplateArg1(text);
        text = text_getString(TEXT_ID_FORMAT_X_OF_Y);
        break;
    }
    case CHARACTER_STATS_ROW_SPIRIT:
        text = text_formatInt(ACTIVE_PLAYER.currentSpirit, buffer);
        font_setTemplateArg0(text);
        if (ACTIVE_PLAYER.stats[STAT_MAX_SPIRIT] >= 0)
        {
            text = text_formatInt(ACTIVE_PLAYER.stats[STAT_MAX_SPIRIT], buffer);
        }
        else
        {
            text = text_formatInt(0, buffer);
        }
        font_setTemplateArg1(text);
        text = text_getString(TEXT_ID_FORMAT_X_OF_Y);
        break;
    case CHARACTER_STATS_ROW_DAMAGE: {
        playerIndex = ACTIVE_PLAYER_INDEX;
        {
            u16 weaponDamage = combat_getWeaponDamage(playerIndex);
            u16 halfWeaponDamage = weaponDamage / 2;
            u32 flatDamage = combat_getFlatDamageBonus(playerIndex);

            value = halfWeaponDamage + flatDamage;
        }
        text = text_formatInt(value, buffer);
        font_setTemplateArg0(text);
        {
            u32 maximumPlayerIndex = ACTIVE_PLAYER_INDEX;
            {
                u16 weaponDamage = combat_getWeaponDamage(maximumPlayerIndex);
                u32 flatDamage = combat_getFlatDamageBonus(maximumPlayerIndex);

                value = weaponDamage + flatDamage;
            }
            text = text_formatInt(value, buffer);
            font_setTemplateArg1(text);
        }
        text = text_getString(TEXT_ID_FORMAT_X_TO_Y);
        break;
    }
    case CHARACTER_STATS_ROW_MELEE_ARMOR: {
        // BUG: armor-signedness: Zero-extension displays negative armor as a large positive value.
        value = ACTIVE_PLAYER.stats[STAT_MELEE_ARMOR];
        text = text_formatInt(value, buffer);
        break;
    }
    case CHARACTER_STATS_ROW_MISSILE_ARMOR:
        // BUG: armor-signedness: Zero-extension displays negative armor as a large positive value.
        value = ACTIVE_PLAYER.stats[STAT_MISSILE_ARMOR];
        text = text_formatInt(value, buffer);
        break;
    case CHARACTER_STATS_ROW_TO_HIT:
        number = ACTIVE_PLAYER.stats[STAT_ACCURACY];

        text = text_formatInt(number, buffer);
        font_setTemplateArg0(text);
        text = text_getString(TEXT_ID_FORMAT_X_PERCENT);
        break;
    case CHARACTER_STATS_ROW_DODGE: {
        // BUG: The displayed avoidance chance can exceed the combat cap.
        if (ACTIVE_PLAYER.stats[STAT_DODGE_PERCENT] >= 0)
        {
            text = text_formatInt(ACTIVE_PLAYER.stats[STAT_DODGE_PERCENT], buffer);
        }
        else
        {
            text = text_formatInt(0, buffer);
        }
        font_setTemplateArg0(text);
        text = text_getString(TEXT_ID_FORMAT_X_PERCENT);
        break;
    }
    case CHARACTER_STATS_ROW_BLOCK:
        // BUG: The displayed avoidance chance can exceed the combat cap.
        text = text_formatInt(ACTIVE_PLAYER.stats[STAT_BLOCK_PERCENT], buffer);
        font_setTemplateArg0(text);
        text = text_getString(TEXT_ID_FORMAT_X_PERCENT);
        break;
    default:
        text = NULL;
        break;
    }

    if (text != NULL)
    {
        gfx_fillBgRect(2, x / 8 - 4, y / 8, 4, 1, 0);
        font_drawString(tile, x, y, text, 2);
    }
}
