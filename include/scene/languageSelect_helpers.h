#pragma once

#include "actor.h"
#include "font.h"
#include "scene.h"
#include "scene/languageSelect.h"
#include "text.h"
#include "variables.h"

// Create one language row, raising and bolding the selected row.
static inline void scene_languageSelect_drawEntryInline(s32 entryIndex)
{
    FontStyle styleIndex;
    s32 color;
    u16 yOffset;
    char *str;
    Actor *obj;
    s32 y;

    if (entryIndex == (s32)SCENE_ARG_LANGUAGE_SELECT_CURSOR)
    {
        styleIndex = FONT_STYLE_11PX_A;
        color = 0;
        yOffset = -1;
    }
    else
    {
        styleIndex = FONT_STYLE_11PX_B;
        color = 3;
        yOffset = 0;
    }
    font_setStyle(styleIndex, color, 0);
    str = text_getString(TEXT_ID_LANGUAGE_NAME_BASE + entryIndex);
    text_objCreateInSlot(&str, entryIndex);
    obj = g_TextObjSlots[entryIndex];
    y = entryIndex * 16 + 0x20;
    // The s16 cast folds the u16 -1 offset back to y - 1.
    y += yOffset;
    text_objSetPos(obj, 0x78, (s16)y);
}
