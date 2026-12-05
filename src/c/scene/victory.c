#include "scene/victory.h"
#include "font.h"
#include "game.h"
#include "gba_io.h"
#include "gfx.h"
#include "input.h"
#include "player.h"
#include "scene.h"
#include "scene/saveLoadMenu.h"
#include "sfx.h"
#include "sprite.h"
#include "system.h"
#include "text.h"
#include "variables.h"

#define VICTORY_RANK_COUNT 10
#define VICTORY_INPUT_DELAY_TICKS 60
#define VICTORY_AUTO_ADVANCE_DELAY_TICKS 140

enum VictoryTimer
{
    VICTORY_TIMER_ACCEPT_INPUT = 0,
    VICTORY_TIMER_AUTO_ADVANCE = 1,
};

/**
 * Show the victory message and the active hero's level-based rank.
 *
 * @romaddress 0x08020888
 */
void scene_victory_enter(void)
{
    s32 rank = 0;
    u32 candidate = 1;
    u32 textBgControl;
    s32 tile;
    u32 level;
    const u32 *minimumLevels;

    gfx_initDisplay(0);
    gfx_enableDisplayFlags(GFX_DISPCNT_OBJ);
    gfx_setupBg(0, VictoryBgCnt0);
    gfx_loadBgAsset(0, MenuBg0Asset, 0, 0, 0, 0);
    gfx_loadPalette(VictoryPalette, 0);
    gfx_setupBg(1, VictoryBgCnt1);
    gfx_loadBgAsset(1, MenuBg1Asset, 0x1ad, 0, 0, 0);
    gfx_disableBg(1);
    gfx_setupBg(2, VictoryBgCnt2);
    gfx_loadBgAsset(2, VictoryBg2Asset, 1, 0, 0, 0);

    textBgControl = VictoryBgCnt3;
    gfx_setupBg(3, textBgControl);
    gfx_loadPalette(UiPalette, 0);
    gfx_setBgOffset(3, 0);
    gfx_setBgScrollSpeedX(1, 0x8000);
    font_setBgTarget(textBgControl);
    gfx_registerPaletteCycles(VictoryPaletteCycles);

    font_setStyle(FONT_STYLE_21PX, 3, -1);
    tile = font_drawLines(0x101, 120, 32, 208,
                          text_getString(TEXT_ID_SAURON_IS_DEFEATED_YOU_ARE_VICTORIOUS), 1);
    font_setStyle(FONT_STYLE_11PX_A, 12, -1);
    tile = font_drawLines(tile, 120, 112, 240, text_getString(TEXT_ID_YOUR_RANKING), 1);

    // Compute the rank based on player level
    level = ACTIVE_PLAYER.level;
    minimumLevels = VictoryRankMinLevels;
    if (level >= minimumLevels[1])
    {
        const u32 *maximumLevels = VictoryRankMaxLevels;
        u32 scanLevel = level;

        do
        {
            if (scanLevel >= minimumLevels[candidate] && scanLevel <= maximumLevels[candidate])
            {
                rank = candidate;
                candidate = VICTORY_RANK_COUNT;
            }
            candidate++;
        } while (candidate < VICTORY_RANK_COUNT);
    }
    if (rank >= VICTORY_RANK_COUNT)
    {
        rank = VICTORY_RANK_COUNT - 1;
    }
    font_drawLines(tile, 120, 128, 240, text_getString(VictoryRankTextIds[rank]), 1);

    sfx_requestSong(0);
    sprite_endFrame();
    gfx_fadeInFromBlack(GFX_BLEND_TARGET_BG0 | GFX_BLEND_TARGET_BG2 | GFX_BLEND_TARGET_BG3);
    gfx_setBlendControl(GFX_BLEND_TARGET_BG1, GFX_BLEND_TARGET_BG0);
    gfx_setBlendAlpha(0, 16);
    gfx_enableBg(1);
    gfx_alphaBlendIn(GFX_BLEND_TARGET_BG1, GFX_BLEND_TARGET_BG0, 6, 4);
    system_startCountdown(VICTORY_TIMER_ACCEPT_INPUT, VICTORY_INPUT_DELAY_TICKS);
    system_startCountdown(VICTORY_TIMER_AUTO_ADVANCE, VICTORY_AUTO_ADVANCE_DELAY_TICKS);
}

/**
 * Open the victory save menu after a button press or when the screen times out.
 *
 * @romaddress 0x08020a70
 */
void scene_victory_tick(void)
{
    if ((system_tickTimer(VICTORY_TIMER_ACCEPT_INPUT) &&
         (PLAYER_KEYS_CURRENT(ACTIVE_PLAYER_INDEX) &
          (A_BUTTON | B_BUTTON | SELECT_BUTTON | START_BUTTON | R_BUTTON | L_BUTTON))) ||
        system_tickTimer(VICTORY_TIMER_AUTO_ADVANCE))
    {
        g_GameFlags.p |= GAME_FLAG_9;
        game_requestSceneChangeWithArgs(SCENE_ID_SAVE_LOAD_MENU, SAVE_LOAD_MODE_SAVE_VICTORY, 0);
    }
}

/**
 * Fade out and clear the victory screen.
 *
 * @romaddress 0x08020ad0
 */
void scene_victory_exit(void)
{
    gfx_alphaBlendOut(GFX_BLEND_TARGET_BG1, GFX_BLEND_TARGET_BG0, 6, 4);
    gfx_disableBg(1);
    gfx_mosaicOutToBlack(GFX_BLEND_ALL_TARGETS);
    sprite_flushList(&g_ActorListMain);
    gfx_commitBgs();
    gfx_clearPaletteAnims();
    sfx_stopAllOnExit();
}
