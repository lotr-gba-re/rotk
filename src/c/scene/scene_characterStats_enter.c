#include "actor.h"
#include "font.h"
#include "game.h"
#include "gba_io.h"
#include "gfx.h"
#include "menu.h"
#include "multiplayer.h"
#include "player.h"
#include "scene.h"
#include "scene/characterStats.h"
#include "sprite.h"
#include "variables.h"

#define PORTRAIT_FIRST_COLOR 0x60

/**
 * Set up and fade in the character stats screen.
 *
 * @romaddress 0x080274f4
 */
void scene_characterStats_enter(void)
{
    MpMessageArgs args;
    u32 textBgControl;

    gfx_initDisplay(0);
    gfx_enableDisplayFlags(GFX_DISPCNT_OBJ);
    gfx_commitBgs();

    gfx_setupBg(3, CharacterStatsBgCnt3);
    gfx_setBgOffset(3, 0);
    gfx_setupBg(0, CharacterStatsBgCnt0);
    gfx_setBgOffset(0, 0);
    gfx_loadBgAsset(0, CharacterStatsBg0Asset, 1, 0, 0, 0);
    gfx_setupBg(1, CharacterStatsBgCnt1);
    gfx_setBgOffset(1, 0);
    gfx_loadBgAsset(1, CharacterStatsKillCountPanelAsset, 0x28e, 0, 20, 14);
    gfx_loadBgAsset(1, CharacterStatsGemCountPanelAsset, 0x2bf, 0, 25, 8);

    gfx_loadBgAssetWithoutPalette(3, HeroPortraitBgAssets[ACTIVE_PLAYER.heroId], 1, 0, 2, 13);
    // Keep the first 0x60 UI colors. The portrait palette follows a two-byte asset header.
    gfx_loadBgPaletteColors((const u16 *)HeroPortraitBgAssets[ACTIVE_PLAYER.heroId] + 1 +
                                PORTRAIT_FIRST_COLOR,
                            PORTRAIT_FIRST_COLOR, 256 - PORTRAIT_FIRST_COLOR);

    textBgControl = CharacterStatsBgCnt2;
    gfx_setupBg(2, textBgControl);
    gfx_setBgOffset(2, 0);
    gfx_loadPalette(UiPalette, 0);
    font_setBgTarget(textBgControl);

    g_SceneCurrent.args[CHARACTER_STATS_ARG_SELECTED_ATTRIBUTE] = 0;
    g_SceneCurrent.args[CHARACTER_STATS_ARG_INPUT_REPEAT_TIMER] = 0;
    if (ACTIVE_PLAYER.attributePoints != 0)
    {
        g_SceneCurrent.args[CHARACTER_STATS_ARG_CAN_SPEND_POINTS] = TRUE;
    }
    else
    {
        g_SceneCurrent.args[CHARACTER_STATS_ARG_CAN_SPEND_POINTS] = FALSE;
    }
    if (g_GameFlags.p & GAME_FLAG_COOP_ACTIVE)
    {
        // This message ignores its payload.
        args.words[0] = 0;
        multiplayer_queueMessage(MP_MSG_CHARACTER_STATS_DRAW, args);
    }
    else
    {
        scene_characterStats_draw(ACTIVE_PLAYER_INDEX);
    }

    menu_createLrButtonIndicators();
    gfx_registerPaletteCycles(CharacterStatsPaletteCycles);

    if (!(g_GameFlags.p & GAME_FLAG_COOP_ACTIVE))
    {
        actor_tickAll();
        sprite_endFrame();
    }
    if (g_GameFlags.p & GAME_FLAG_COOP_ACTIVE)
    {
        gfx_fadeInFromBlackCoop(GFX_BLEND_ALL_TARGETS);
    }
    else
    {
        gfx_fadeInFromBlack(GFX_BLEND_ALL_TARGETS);
    }
    g_GameFlags.p = (g_GameFlags.p | GAME_FLAG_18) & ~(GAME_FLAG_REQUEST_OVERLAY | GAME_FLAG_20);
}
