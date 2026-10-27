#pragma once

#include "game.h"
#include "menu.h"
#include "scene.h"
#include "scene/optionsMenu.h"
#include "variables.h"

// Highlight the cursor row or grey out unavailable difficulty selection.
static inline s32 scene_optionsMenu_rowColor(s32 row, s32 cursor)
{
    s32 color;

    if ((row == OPTIONS_ROW_DIFFICULTY || cursor == OPTIONS_ROW_DIFFICULTY) &&
        (g_MenuReturnScene != SCENE_ID_MAIN_MENU || (g_GameFlags.p & GAME_FLAG_COOP_ACTIVE) != 0))
    {
        color = 6;
    }
    else
    {
        color = 3;
        if (row == cursor)
        {
            color = 0;
        }
    }
    return color;
}
