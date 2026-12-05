#pragma once

#include "font.h"
#include "hud.h"
#include "item.h"
#include "player.h"
#include "scene.h"
#include "variables.h"

static inline void item_affix_setNameColor(u8 playerIndex, u8 gameplayColor, u8 menuColor)
{
    if (g_SceneCurrent.id == SCENE_ID_GAMEPLAY)
    {
        PLAYER_HUD(playerIndex).textColor = gameplayColor;
    }
    else
    {
        PLAYER_HUD(playerIndex).textColor = menuColor;
    }
}

static inline void item_affix_truncateDisplayName(char *dst, char *nameStart, u16 maxWidth)
{
    FontDesc *previousFont = g_FontRenderCtx.fontDesc;

    // HACK: Assume the drawing font is 8px A, as used by item panels and the loot HUD.
    //       Many callers set the correct font _after_ the truncation check, which
    //       makes the truncation check operate with the wrong font.
    g_FontRenderCtx.fontDesc = &g_FontDescriptors[FONT_STYLE_8PX_A];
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
    g_FontRenderCtx.fontDesc = previousFont;
}

static inline void item_affix_truncateNameWithEllipsis(char *dst, char *nameStart, u16 maxWidth)
{
#ifdef BUGFIX
    item_affix_truncateDisplayName(dst, nameStart, maxWidth);
#else
    // BUG: The active font can differ from the item name's drawing font.
    if (font_getStringWidth(nameStart) > maxWidth)
    {
        do
        {
            *--dst = '\0';
        } while (font_getStringWidth(nameStart) > maxWidth);

        {
            char *end = dst;
            // Reserve four source bytes, then backtrack to a space or the name's start.
            // BUG: A fitted prefix shorter than four bytes backtracks before nameStart.
            while (dst > end - 4 || (*dst != ' ' && dst != nameStart))
            {
                *dst-- = '\0';
            }
        }
        // BUG: Reserving four bytes does not guarantee enough pixel width for " ...".
        *dst++ = ' ';
        *dst++ = '.';
        *dst++ = '.';
        *dst = '.';
    }
#endif
}
