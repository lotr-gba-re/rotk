#include "game.h"
#include "gfx.h"
#include "hud.h"
#include "player.h"
#include "variables.h"

#include "level_cap.h"

/**
 * Draw the player's XP bar when visible and clear its redraw flag even if drawing is suppressed.
 *
 * REPLACES (whole function): hud_drawXpBar @0x08028b7c.
 */
void levelCap_drawXpBar(u32 playerIndex)
{
    // CHANGE START: Use an empty bar when there is no next level.
    const Player *player = &PLAYER(playerIndex);
    s32 frame;

    if (player->level < LEVEL_CAP_MAX_LEVEL_INDEX)
    {
        frame =
            hud_getBarFrame(player->experience, XpThresholds[player->level], HUD_XP_BAR_LAST_FRAME);
    }
    else
    {
        frame = 0;
    }
    // CHANGE END

    if (playerIndex == ACTIVE_PLAYER_INDEX && !(g_GameFlags.p & GAME_FLAG_OVERLAY))
    {
        gfx_loadBgAsset(0, HudXpBarBgAssets[frame], 0x38, 0, 0, 0x10);
    }

    PLAYER_HUD(playerIndex).flags.p &= ~HUD_FLAG_XP_DIRTY;
}
