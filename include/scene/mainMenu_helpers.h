#pragma once

#include "font.h"
#include "scene/mainMenu.h"
#include "text.h"

/** Draw one menu row: entry text centered at x 0x78, tile base and y derived from the row. */
static inline void scene_mainMenu_drawEntryInline(s32 entryIndex, s32 color)
{
    char *str;
    s32 tileBase;
    s32 y;

    tileBase = entryIndex * 0x1e + 1;
    y = entryIndex * 8 + 0x60;
    str = text_getString(TEXT_ID_MAIN_MENU_ENTRY_BASE + entryIndex);
    font_setStyle(FONT_STYLE_8PX_B, color, 0);
    font_drawString(tileBase, 0x78, y, str, 1);
}
