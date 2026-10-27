#pragma once

#include "font.h"
#include "scene.h"
#include "scene/saveLoadMenu.h"
#include "text.h"
#include "variables.h"

/** Draw a yes/no prompt: its text at the left, then the pair via drawYesNo. */
static inline void scene_saveLoadMenu_drawConfirmPrompt(s32 promptId)
{
    char *str = text_getString(promptId);

    g_SceneCurrent.args[SCENE_ARG_SAVE_LOAD_FREE_SLOT_INDEX] =
        font_drawString(0x1f, 8, 0x8a, str, 0);
    scene_saveLoadMenu_drawYesNo();
}
