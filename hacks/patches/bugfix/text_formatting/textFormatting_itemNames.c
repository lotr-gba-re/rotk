#include "font.h"
#include "game.h"
#include "hud.h"
#include "item.h"
#include "item_affix_helpers.h"
#include "player.h"
#include "save.h"
#include "scene.h"
#include "text.h"
#include "text_ids.h"
#include "variables.h"

// Replace trailing words with " ..." within the original byte capacity and pixel width.
static void truncateNameWithEllipsis(char *dst, char *nameStart, u16 maxWidth)
{
    if (font_getStringWidth(nameStart) > maxWidth)
    {
        char *end = dst;
        u32 markerBytes = sizeof(ITEM_NAME_ELLIPSIS) - 1;
        u32 markerWidth = font_getStringWidth(ITEM_NAME_ELLIPSIS);

        while (dst > nameStart && ((u32)(end - dst) < markerBytes ||
                                   font_getStringWidth(nameStart) + markerWidth > maxWidth))
        {
            do
            {
                dst--;
            } while (dst > nameStart && *dst != ' ');
            *dst = '\0';
        }
        if (dst > nameStart)
        {
            const char *marker = ITEM_NAME_ELLIPSIS;

            while (*marker != '\0')
            {
                *dst++ = *marker++;
            }
            *dst = '\0';
        }
        else
        {
            u32 dots = end - nameStart;
            u32 i;

            if (dots > markerBytes - 1)
            {
                dots = markerBytes - 1;
            }
            for (i = 0; i < dots; i++)
            {
                nameStart[i] = '.';
            }
            nameStart[dots] = '\0';
            while (dots > 0 && font_getStringWidth(nameStart) > maxWidth)
            {
                nameStart[--dots] = '\0';
            }
        }
    }
}

/**
 * Build an item's localized display name and set the active player's HUD text color.
 * Ordinary items include affixes, a two-handed marker, and an arrow count as applicable.
 * Unique items use only their base name, without a two-handed marker or width truncation.
 * The text language package and current font must be initialized.
 *
 * @param dst Zero-filled buffer large enough for the full untruncated name and terminator.
 * @param item Valid, nonempty item handle, not a gem-stack payload.
 * @param maxWidth Pixel truncation threshold in the current font.
 *
 * @return The original dst pointer.
 *
 * REPLACES (whole function): item_affix_formatName @0x0802b064.
 */
char *textFormatting_formatName(char *dst, Item item, u16 maxWidth)
{
    char *nameStart;
    u8 playerIndex = ACTIVE_PLAYER_INDEX;

    nameStart = dst;

    if (ITEM_HAS_SUFFIX(item) ||
        (item.d.itemType == ITEM_TYPE_UNIQUE && item.d.baseIndex < UNIQUE_CARRIED_PASSIVE_BAND_END))
    {
        // HACK: Identical branches keep the color constant next to its store.
        if (g_SceneCurrent.id == SCENE_ID_GAMEPLAY)
        {
            PLAYER_HUD(playerIndex).textColor = HUD_TEXT_COLOR_GAMEPLAY_RED;
        }
        else
        {
            PLAYER_HUD(playerIndex).textColor = HUD_TEXT_COLOR_MENU_RED;
        }
        if (item.d.itemType == ITEM_TYPE_UNIQUE &&
            item.d.baseIndex < UNIQUE_CARRIED_PASSIVE_BAND_END)
        {
            text_appendString(dst, ITEM_BASE(item).nameId);
            {
                u32 baseIndex = item.d.baseIndex;
                if (baseIndex >= UNIQUE_WEAPON_BAND_END)
                {
                    return nameStart;
                }
            }
            item_affix_setNameColor(playerIndex, HUD_TEXT_COLOR_GAMEPLAY_BLUE,
                                    HUD_TEXT_COLOR_MENU_BLUE);
            return nameStart;
        }
    }
    else
    {
        if ((ITEM_HAS_PREFIX(item) && item.d.itemType != ITEM_TYPE_ARROW) ||
            (item.d.itemType == ITEM_TYPE_UNIQUE && item.d.baseIndex < UNIQUE_ITEM_COUNT))
        {
            item_affix_setNameColor(playerIndex, HUD_TEXT_COLOR_GAMEPLAY_GREEN,
                                    HUD_TEXT_COLOR_MENU_GREEN);

            if (item.d.itemType == ITEM_TYPE_UNIQUE && item.d.baseIndex < UNIQUE_ITEM_COUNT)
            {
                if (item.d.baseIndex < UNIQUE_WEAPON_BAND_END ||
                    item.d.baseIndex >= UNIQUE_CARRIED_PASSIVE_BAND_END)
                {
                    item_affix_setNameColor(playerIndex, HUD_TEXT_COLOR_GAMEPLAY_BLUE,
                                            HUD_TEXT_COLOR_MENU_BLUE);
                }
                text_appendString(dst, ITEM_BASE(item).nameId);
                return nameStart;
            }
        }
        else
        {
            if (ITEM_BASE_METADATA(item).flags.p & ITEM_FLAG_ANCIENT)
            {
                item_affix_setNameColor(playerIndex, HUD_TEXT_COLOR_GAMEPLAY_BLUE,
                                        HUD_TEXT_COLOR_MENU_BLUE);
            }
            else
            {
                item_affix_setNameColor(playerIndex, HUD_TEXT_COLOR_GAMEPLAY_YELLOW,
                                        HUD_TEXT_COLOR_MENU_YELLOW);
            }
        }
    }

    if (g_SaveGlobals.d.language != LANGUAGE_EN)
    {
        dst = text_appendString(dst, ITEM_BASE(item).nameId);
        {
            // CHANGE START (arrow count): Only real affixes need separators.
            if ((ITEM_HAS_PREFIX(item) && item.d.itemType != ITEM_TYPE_ARROW) ||
                ITEM_HAS_SUFFIX(item))
            {
                // French typography: space before ':'
                if (g_SaveGlobals.d.language == LANGUAGE_FR)
                {
                    *dst++ = ' ';
                }
                if (!LANGUAGE_SUFFIX_FIRST(g_SaveGlobals.d.language))
                {
                    *dst++ = ':';
                }
                *dst++ = ' ';
            }
        }
        // CHANGE END
        if (!LANGUAGE_SUFFIX_FIRST(g_SaveGlobals.d.language))
        {
            if (ITEM_HAS_PREFIX(item) && item.d.itemType != ITEM_TYPE_ARROW)
            {
                dst = text_appendString(dst, ITEM_PREFIX(item).nameId);
            }
            if (ITEM_HAS_SUFFIX(item))
            {
                // CHANGE (arrow count): Do not treat stack sizes as prefixes.
                if (ITEM_HAS_PREFIX(item) && item.d.itemType != ITEM_TYPE_ARROW)
                {
                    *dst++ = ',';
                    *dst++ = ' ';
                }
                dst = text_appendString(dst, ITEM_SUFFIX(item).nameId);
            }
        }
        else
        {
            if (ITEM_HAS_SUFFIX(item))
            {
                dst = text_appendString(dst, ITEM_SUFFIX(item).nameId);
                // CHANGE (arrow count): Do not treat stack sizes as prefixes.
                if (ITEM_HAS_PREFIX(item) && item.d.itemType != ITEM_TYPE_ARROW)
                {
                    *dst++ = ',';
                    *dst++ = ' ';
                }
            }
            if (ITEM_HAS_PREFIX(item) && item.d.itemType != ITEM_TYPE_ARROW)
            {
                dst = text_appendString(dst, ITEM_PREFIX(item).nameId);
            }
        }
    }
    else
    {
        if (ITEM_HAS_PREFIX(item) && item.d.itemType != ITEM_TYPE_ARROW)
        {
            dst = text_appendString(dst, ITEM_PREFIX(item).nameId);
            *dst++ = ' ';
        }
        dst = text_appendString(dst, ITEM_BASE(item).nameId);
        if (ITEM_HAS_SUFFIX(item))
        {
            *dst++ = ' ';
            dst = text_appendString(dst, ITEM_SUFFIX(item).nameId);
        }
    }

    if (ITEM_BASE_METADATA(item).flags.p & ITEM_FLAG_TWO_HANDED)
    {
        *dst++ = ' ';
        dst = text_appendString(dst, TEXT_ID_2H);
    }

    {
        if (item.d.itemType == ITEM_TYPE_ARROW)
        {
            // French typography: space before ':'
            if (g_SaveGlobals.d.language == LANGUAGE_FR)
            {
                *dst++ = ' ';
            }
            *dst++ = ':';
            *dst++ = ' ';
            dst = text_formatInt(item.d.prefixIndex, dst);
            while (*dst != '\0')
            {
                dst++;
            }
            *dst++ = ' ';
            dst = text_appendString(dst, TEXT_ID_ARROWS);
        }
    }

    // CHANGE: Use bounded truncation with room for the ellipsis.
    truncateNameWithEllipsis(dst, nameStart, maxWidth);

    if (ITEM_BASE_METADATA(item).flags.p & ITEM_FLAG_ANCIENT)
    {
        item_affix_setNameColor(playerIndex, HUD_TEXT_COLOR_GAMEPLAY_BLUE,
                                HUD_TEXT_COLOR_MENU_BLUE);
    }
    return nameStart;
}
