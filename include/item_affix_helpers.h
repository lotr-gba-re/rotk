#pragma once

#include "font.h"
#include "item.h"
#include "player.h"
#include "scene.h"
#include "variables.h"

static inline void item_affix_setNameColor(u8 playerIndex, u8 gameplayColor, u8 menuColor)
{
    if (g_SceneCurrent.id == SCENE_ID_GAMEPLAY)
    {
        g_PlayerHuds[playerIndex].textColor = gameplayColor;
    }
    else
    {
        g_PlayerHuds[playerIndex].textColor = menuColor;
    }
}

static inline void item_affix_truncateNameWithEllipsis(char *dst, char *nameStart, u16 maxWidth)
{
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
}
