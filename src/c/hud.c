#include "hud.h"
#include "actor.h"
#include "actor/corruptionMeter.h"
#include "font.h"
#include "game.h"
#include "gfx.h"
#include "hud_helpers.h"
#include "mission.h"
#include "player.h"
#include "sprite.h"
#include "text.h"
#include "variables.h"

// Local helper macros for accessing the HUD of the current player
#define HUD PLAYER_HUD(playerIndex)
#define HUD_CAN_DRAW (playerIndex == ACTIVE_PLAYER_INDEX && !(g_GameFlags.p & GAME_FLAG_OVERLAY))

#define HUD_INDICATOR_COUNT_DRAW_TIMER 19
#define HUD_BOSS_HEALTH_LAST_FRAME 14

#define HUD_SKILL_PANEL_SHOW_FRAMES 150
#define HUD_SKILL_PANEL_REVEAL_DELAY 1
#define HUD_SKILL_PANEL_RETRACT_DELAY 2
#define HUD_SKILL_PANEL_FRAME_COUNT 4
#define HUD_SKILL_PANEL_TIMER_EXPIRED 0xffff

#define PLAYER_HAS_SELECTED_SKILL(playerIndex)                                                     \
    ((PLAYER(playerIndex).optionFlags.p & PLAYER_OPTION_FLAG_QUICK_SKILL_SELECT)                   \
         ? PLAYER(playerIndex).selectedActiveSkill.index != QUICK_CAST_SLOT_NONE                   \
         : PLAYER(playerIndex).selectedActiveSkill.cycleSkillIndex != ACTIVE_SKILL_NONE)

/**
 * Load the active player's HUD assets and initialize the requested player's HUD state.
 *
 * @param deferRedraw Queue resource bars and status colors for a later tick instead of
 * refreshing them immediately.
 *
 * @romaddress 0x08028870
 */
void hud_init(u32 playerIndex, bool deferRedraw)
{
    if (playerIndex == ACTIVE_PLAYER_INDEX)
    {
        gfx_setBgOffset(0, 0);
        gfx_loadBgAsset(0, HudFrameBgAsset, 1, 0, 11, 18);
        HUD.textBackgroundMap = gfx_loadBgAsset(0, HudTextBackgroundBgAsset, 5, 0, 3, 19);
        gfx_loadBgAsset(0, HudInitialHpBgAsset, 0x28, 0, 3, 18);
        gfx_loadBgAsset(0, HudInitialSpiritBgAsset, 0x30, 0, 19, 18);
        gfx_loadBgAsset(0, HudInitialXpBgAsset, 0x38, 0, 0, 16);
        gfx_loadBgAsset(0, HudInitialIndicatorBgAsset, 0x44, 0, 27, 17);
        gfx_loadBgAsset(0, HeroSkillIconBackgroundBgAssets[PLAYER(playerIndex).heroId], 0x56, 1, 0,
                        0);
        font_setBgTarget(GameplayBgCnt0);
    }

    if ((PLAYER(playerIndex).optionFlags.p & PLAYER_OPTION_FLAG_QUICK_SKILL_SELECT) ||
        PLAYER(playerIndex).selectedActiveSkill.cycleSkillIndex == ACTIVE_SKILL_NONE ||
        deferRedraw == TRUE)
    {
        if (PLAYER(playerIndex).statusFlags.p & PLAYER_STATUS_FLAG_UNSPENT_POINTS)
        {
            if (playerIndex == ACTIVE_PLAYER_INDEX)
            {
                gfx_loadBgAsset(0, HudUnspentPointsBgAsset, 0x56, 1, 0, 0);
            }
        }
        else
        {
            if (playerIndex == ACTIVE_PLAYER_INDEX)
            {
                gfx_loadBgAsset(0, HudEmptySkillBgAsset, 0x56, 1, 0, 0);
            }
        }
        HUD.skillPanelState = HUD_SKILL_PANEL_IDLE;
    }
    else if (!deferRedraw)
    {
        skill_active_handleCycleCastModeInput(playerIndex, TRUE);
        HUD.skillPanelTimer = 0;
        HUD.skillPanelFrame = 0;
        HUD.skillPanelState = HUD_SKILL_PANEL_REVEALING;
    }

    if (deferRedraw)
    {
        HUD.flags.p |= HUD_FLAG_HP_DIRTY | HUD_FLAG_SPIRIT_DIRTY | HUD_FLAG_XP_DIRTY | HUD_FLAG_6 |
                       HUD_FLAG_STATUS_PALETTE_DIRTY;
    }
    else
    {
        g_HudCompassDirection = 0;
        HUD.textColor = HUD_TEXT_COLOR_GAMEPLAY_YELLOW;
        hud_drawHpBar(playerIndex);
        hud_drawSpiritBar(playerIndex);
        hud_drawXpBar(playerIndex);
        hud_drawIndicator(playerIndex);
        hud_tickSkillPanel(playerIndex);

        if (HUD.corruptionMeter == NULL)
        {
            HUD.corruptionMeter = actor_corruptionMeter_create(playerIndex);
        }
        hud_updateStatusPalette(playerIndex);
    }

    HUD.flags.p &= ~HUD_FLAG_SKILL_UNAVAILABLE;
    hud_updateSkillPalette(playerIndex);
}

/**
 * Advance a player's HUD by one frame, redrawing dirty resources and updating its indicators.
 * Contextual text is left alone during in-game dialogue.
 *
 * @romaddress 0x08028aec
 */
void hud_tick(s32 playerIndex)
{
    if (HUD.flags.p & HUD_FLAG_HP_DIRTY)
    {
        hud_drawHpBar(playerIndex);
    }
    if (HUD.flags.p & HUD_FLAG_SPIRIT_DIRTY)
    {
        hud_drawSpiritBar(playerIndex);
    }
    if (HUD.flags.p & HUD_FLAG_XP_DIRTY)
    {
        hud_drawXpBar(playerIndex);
    }

    hud_drawIndicator(playerIndex);
    if (HUD.skillPanelState != HUD_SKILL_PANEL_IDLE)
    {
        hud_tickSkillPanel(playerIndex);
    }
    hud_updateSkillPalette(playerIndex);

    if (HUD.flags.p & HUD_FLAG_STATUS_PALETTE_DIRTY)
    {
        hud_updateStatusPalette(playerIndex);
    }

    if (!(g_GameFlags.p & GAME_FLAG_IN_GAME_DIALOG))
    {
        hud_drawText(playerIndex);
    }
}

/**
 * Draw the player's XP bar when visible and clear its redraw flag even if drawing is suppressed.
 *
 * @romaddress 0x08028b7c
 */
void hud_drawXpBar(u32 playerIndex)
{
    // BUG: The maximum level has no corresponding XP threshold.
    s32 frame = hud_getBarFrame(PLAYER(playerIndex).experience,
                                XpThresholds[PLAYER(playerIndex).level], HUD_XP_BAR_LAST_FRAME);

    if (HUD_CAN_DRAW)
    {
        gfx_loadBgAsset(0, HudXpBarBgAssets[frame], 0x38, 0, 0, 0x10);
    }

    HUD.flags.p &= ~HUD_FLAG_XP_DIRTY;
}

/**
 * Update the active player's compass, boss health bar, or temporary arrow or kingsfoil count.
 * Overlays suppress drawing and pause the temporary count's timer.
 *
 * @romaddress 0x08028c18
 */
void hud_drawIndicator(u32 playerIndex)
{
    char numberBuffer[16];
    s32 count;
    s32 frame;
    const void *asset;

    if (playerIndex != ACTIVE_PLAYER_INDEX)
    {
        return;
    }

    if (g_HudCompassTarget == NULL || g_HudCompassTarget->type != ACTOR_TYPE_COMPASS_TARGET)
    {
        // No valid target. Spin the compass one step per HUD update.
        g_HudCompassDirection++;
    }
    else
    {
        s32 direction = actor_direction8Toward(PLAYER(playerIndex).ownerActor, g_HudCompassTarget);

        g_HudCompassDirection = direction;
    }

    if (g_HudCompassDirection > DIRECTION8_NORTHWEST)
    {
        g_HudCompassDirection = DIRECTION8_NORTH;
    }

    // Keep updating the compass while drawing is suppressed.
    if (!HUD_CAN_DRAW)
    {
        return;
    }

    if (HUD.flags.p & HUD_FLAG_SHOW_KINGSFOIL_COUNT)
    {
        if (--HUD.indicatorTimer == HUD_INDICATOR_COUNT_DRAW_TIMER)
        {
            gfx_fillTilemapRectSequential(g_BgGlobals.layers[0].tilemap, 27, 17, 3, 3, 0x44);
            gfx_loadBgAsset(0, HudCountIndicatorBgAsset, 0x44, 0, 27, 17);

            if (HUD_CAN_DRAW)
            {
                font_setStyle(FONT_STYLE_11PX_B, HUD_TEXT_COLOR_GAMEPLAY_RED, -1);
            }

            count =
                PLAYER(playerIndex).kingsfoilHerbs.fresh + PLAYER(playerIndex).kingsfoilHerbs.dried;
            font_drawString(0x4d, 229, 143, text_formatInt(count, numberBuffer), 1);
        }
        else if (HUD.indicatorTimer == 0)
        {
            HUD.flags.p &= ~HUD_FLAG_SHOW_KINGSFOIL_COUNT;
        }

        return;
    }

    if (HUD.flags.p & HUD_FLAG_SHOW_ARROW_COUNT)
    {
        if (--HUD.indicatorTimer == HUD_INDICATOR_COUNT_DRAW_TIMER)
        {
            gfx_fillTilemapRectSequential(g_BgGlobals.layers[0].tilemap, 27, 17, 3, 3, 0x44);
            gfx_loadBgAsset(0, HudCountIndicatorBgAsset, 0x44, 0, 27, 17);

            if (HUD_CAN_DRAW)
            {
                font_setStyle(FONT_STYLE_11PX_B, HUD_TEXT_COLOR_GAMEPLAY_GREEN, -1);
            }

            // Arrow stacks store their count in the item's prefix byte.
            if (PLAYER(playerIndex).inventory.slots.offhand.d.itemType != ITEM_TYPE_EMPTY)
            {
                count = PLAYER(playerIndex).inventory.slots.offhand.d.prefixIndex;
            }
            else
            {
                count = 0;
            }

            font_drawString(0x4d, 229, 143, text_formatInt(count, numberBuffer), 1);
        }
        else if (HUD.indicatorTimer == 0)
        {
            HUD.flags.p &= ~HUD_FLAG_SHOW_ARROW_COUNT;
        }

        return;
    }

    // The shared boss bar uses player 0's flag regardless of the active player.
    if (PLAYER_HUD(0).flags.p & HUD_FLAG_SHOW_BOSS_HEALTH)
    {
        if (g_BossHealthBarTarget->currentHp <= 0)
        {
            frame = 0;
        }
        else
        {
            frame = g_BossHealthBarTarget->currentHp * HUD_BOSS_HEALTH_LAST_FRAME /
                    g_BossHealthBarMaxHp;
        }
        asset = HudBossHealthBarBgAssets[frame];
    }
    else if (HUD.flags.p & HUD_FLAG_NEAR_MISSION_WARP)
    {
        asset = HudNearWarpCompassBgAssets[g_HudCompassDirection];
    }
    else
    {
        asset = HudCompassBgAssets[g_HudCompassDirection];
    }

    gfx_fillTilemapRectSequential(g_BgGlobals.layers[0].tilemap, 27, 17, 3, 3, 0x44);
    gfx_loadBgAsset(0, asset, 0x44, 0, 27, 17);
}

/**
 * Advance the skill panel animation by one frame.
 * Dirty requests refresh an open panel's icon and restart its display timer.
 *
 * @romaddress 0x08028ec0
 */
void hud_tickSkillPanel(u32 playerIndex)
{
    u32 activeSkillIndex;

    switch (HUD.skillPanelState)
    {
    case HUD_SKILL_PANEL_REVEALING:
        if (--HUD.skillPanelTimer == HUD_SKILL_PANEL_TIMER_EXPIRED)
        {
            if (HUD.skillPanelFrame < HUD_SKILL_PANEL_FRAME_COUNT)
            {
                if (!(g_GameFlags.p & GAME_FLAG_OVERLAY) && playerIndex == ACTIVE_PLAYER_INDEX)
                {
                    gfx_loadBgAsset(0, HudSkillPanelBgAssets[HUD.skillPanelFrame], 0x56, 1, 0, 0);
                }

                HUD.flags.p &= ~HUD_FLAG_UNSPENT_POINTS;
                HUD.skillPanelTimer = HUD_SKILL_PANEL_REVEAL_DELAY;
                HUD.skillPanelFrame++;
            }
            else
            {
                HUD.flags.p |= HUD_FLAG_SKILL_PANEL_DIRTY;
            }
        }
        break;

    case HUD_SKILL_PANEL_SHOWING:
        if (--HUD.skillPanelTimer == HUD_SKILL_PANEL_TIMER_EXPIRED)
        {
            HUD.skillPanelTimer = 0;
            HUD.skillPanelFrame = HUD_SKILL_PANEL_FRAME_COUNT;
            HUD.skillPanelState = HUD_SKILL_PANEL_RETRACTING;
        }
        break;

    case HUD_SKILL_PANEL_RETRACTING:
        if (--HUD.skillPanelTimer == HUD_SKILL_PANEL_TIMER_EXPIRED)
        {
            if (HUD.skillPanelFrame != 0)
            {
                HUD.skillPanelFrame--;
                if (HUD_CAN_DRAW)
                {
                    gfx_loadBgAsset(0, HudSkillPanelBgAssets[HUD.skillPanelFrame], 0x56, 1, 0, 0);
                }

                HUD.flags.p &= ~HUD_FLAG_UNSPENT_POINTS;
                HUD.skillPanelTimer = HUD_SKILL_PANEL_RETRACT_DELAY;
            }
            else
            {
                if (PLAYER(playerIndex).statusFlags.p & PLAYER_STATUS_FLAG_UNSPENT_POINTS)
                {
                    if (HUD_CAN_DRAW)
                    {
                        gfx_loadBgAsset(0, HudUnspentPointsBgAsset, 0x56, 1, 0, 0);
                    }
                    HUD.flags.p |= HUD_FLAG_UNSPENT_POINTS;
                }
                else
                {
                    if (!(g_GameFlags.p & GAME_FLAG_OVERLAY) && playerIndex == ACTIVE_PLAYER_INDEX)
                    {
                        gfx_loadBgAsset(0, HudEmptySkillBgAsset, 0x56, 1, 0, 0);
                    }
                    HUD.flags.p &= ~HUD_FLAG_UNSPENT_POINTS;
                }
                HUD.skillPanelState = HUD_SKILL_PANEL_IDLE;
            }
        }
        break;

    case HUD_SKILL_PANEL_DRAW_UNSPENT_POINTS:
        if (!(g_GameFlags.p & GAME_FLAG_OVERLAY) && playerIndex == ACTIVE_PLAYER_INDEX)
        {
            gfx_loadBgAsset(0, HudUnspentPointsBgAsset, 0x56, 1, 0, 0);
        }
        HUD.flags.p |= HUD_FLAG_UNSPENT_POINTS;
        HUD.skillPanelState = HUD_SKILL_PANEL_IDLE;
        break;

    default:
        break;
    }

    if ((HUD.flags.p & HUD_FLAG_SKILL_PANEL_DIRTY) && HUD.skillPanelState != HUD_SKILL_PANEL_IDLE)
    {
        if (PLAYER_HAS_SELECTED_SKILL(playerIndex))
        {
            if (PLAYER(playerIndex).optionFlags.p & PLAYER_OPTION_FLAG_QUICK_SKILL_SELECT)
            {
                activeSkillIndex =
                    PLAYER(playerIndex)
                        .quickSelectActiveSkills[PLAYER(playerIndex).selectedActiveSkill.index];
            }
            else
            {
                activeSkillIndex = PLAYER(playerIndex).selectedActiveSkill.cycleSkillIndex;
            }
        }
        else
        {
            activeSkillIndex = 0;
        }

        if (PLAYER_HAS_SELECTED_SKILL(playerIndex))
        {
            if (!(g_GameFlags.p & GAME_FLAG_OVERLAY) && playerIndex == ACTIVE_PLAYER_INDEX)
            {
                gfx_loadBgAsset(0, PLAYER(playerIndex).activeSkillIcons[activeSkillIndex], 0x56, 1,
                                0, 0);
            }
            HUD.flags.p &= ~HUD_FLAG_UNSPENT_POINTS;
        }
        else if (PLAYER(playerIndex).statusFlags.p & PLAYER_STATUS_FLAG_UNSPENT_POINTS)
        {
            if (HUD_CAN_DRAW)
            {
                gfx_loadBgAsset(0, HudUnspentPointsBgAsset, 0x56, 1, 0, 0);
            }
            HUD.flags.p |= HUD_FLAG_UNSPENT_POINTS;
        }
        else
        {
            if (HUD_CAN_DRAW)
            {
                gfx_loadBgAsset(0, HudEmptySkillBgAsset, 0x56, 1, 0, 0);
            }
            HUD.flags.p &= ~HUD_FLAG_UNSPENT_POINTS;
        }

        HUD.skillPanelState = HUD_SKILL_PANEL_SHOWING;
        HUD.skillPanelTimer = HUD_SKILL_PANEL_SHOW_FRAMES;
        HUD.flags.p &= ~HUD_FLAG_SKILL_PANEL_DIRTY;
    }
    else
    {
        HUD.flags.p &= ~HUD_FLAG_SKILL_PANEL_DIRTY;
    }
}

/**
 * Update the selected skill's palette when its cast availability changes.
 * Keep the unspent-points graphic in its normal colors.
 *
 * @romaddress 0x0802939c
 */
void hud_updateSkillPalette(u32 playerIndex)
{
    u32 activeSkillIndex;
    bool32 canCast;

    if (PLAYER(playerIndex).optionFlags.p & PLAYER_OPTION_FLAG_QUICK_SKILL_SELECT)
    {
        // BUG: The no-selection sentinels index past the three quick cast slots.
        activeSkillIndex =
            PLAYER(playerIndex)
                .quickSelectActiveSkills[PLAYER(playerIndex).selectedActiveSkill.index];
    }
    else
    {
        activeSkillIndex = PLAYER(playerIndex).selectedActiveSkill.cycleSkillIndex;
    }

    canCast = skill_active_canCast(playerIndex, activeSkillIndex);
    if (HUD_CAN_DRAW)
    {
        if (!canCast && !(HUD.flags.p & HUD_FLAG_UNSPENT_POINTS))
        {
            if (!(HUD.flags.p & HUD_FLAG_SKILL_UNAVAILABLE))
            {
                gfx_loadPalette(HudUncastableSkillPaletteAsset, 1);
                HUD.flags.p |= HUD_FLAG_SKILL_UNAVAILABLE;
            }
        }
        else
        {
            if (HUD.flags.p & HUD_FLAG_SKILL_UNAVAILABLE)
            {
                gfx_loadPalette(HudCastableSkillPaletteAsset, 1);
                HUD.flags.p &= ~HUD_FLAG_SKILL_UNAVAILABLE;
            }
        }
    }
}

/**
 * Refresh the HUD's poison and fear colors and clear the pending status palette update.
 *
 * @romaddress 0x0802948c
 */
void hud_updateStatusPalette(u32 playerIndex)
{
    const void *paletteAsset;

    if (playerIndex == ACTIVE_PLAYER_INDEX)
    {
        if ((HUD.flags.p & HUD_FLAG_POISON) && (HUD.flags.p & HUD_FLAG_FEAR))
        {
            paletteAsset = HudPoisonFearPaletteAsset;
        }
        else if (HUD.flags.p & HUD_FLAG_POISON)
        {
            paletteAsset = HudPoisonPaletteAsset;
        }
        else if (HUD.flags.p & HUD_FLAG_FEAR)
        {
            paletteAsset = HudFearPaletteAsset;
        }
        else
        {
            // Restore the normal colors from the HUD frame's embedded palette.
            paletteAsset = HudFrameBgAsset;
        }

        gfx_loadPalette(paletteAsset, 0);
    }

    HUD.flags.p &= ~HUD_FLAG_STATUS_PALETTE_DIRTY;
}

/**
 * Refresh contextual text and consume this frame's requests even when drawing is suppressed.
 *
 * @romaddress 0x0802951c
 */
void hud_drawText(u32 playerIndex)
{
    if (HUD_CAN_DRAW)
    {
        font_setStyle(FONT_STYLE_8PX_A, HUD.textColor, -1);
    }

    if (!(HUD.flags.p & HUD_FLAG_LOOT_TEXT) && !(HUD.flags.p & HUD_FLAG_TEXT_CLEARED) &&
        !(HUD.flags.p & HUD_FLAG_CONTEXT_TEXT))
    {
        if (HUD_CAN_DRAW)
        {
            gfx_drawBgTilemap(0, HUD.textBackgroundMap, 5, 0, 3, 19);
        }
        HUD.flags.p |= HUD_FLAG_TEXT_CLEARED;
    }
    else if (HUD.flags.p & HUD_FLAG_TEXT_DIRTY)
    {
        if (HUD_CAN_DRAW)
        {
            gfx_drawBgTilemap(0, HUD.textBackgroundMap, 5, 0, 3, 19);
            font_drawString(0x10, 25, 152, HUD.text, 0);
        }
        HUD.flags.p &= ~HUD_FLAG_TEXT_CLEARED;
    }

    HUD.flags.p &= ~(HUD_FLAG_LOOT_TEXT | HUD_FLAG_TEXT_DIRTY | HUD_FLAG_CONTEXT_TEXT);
}

/**
 * Create a player's corruption meter in the HUD.
 *
 * @return The new actor, or NULL when allocation fails.
 *
 * @romaddress 0x08029680
 */
struct Actor *actor_corruptionMeter_create(u32 playerIndex)
{
    Actor *actor = actor_allocMain();

    if (actor != NULL)
    {
        sprite_setPosition(actor, 216 << 16, 0);
        actor->type = ACTOR_TYPE_CORRUPTION_METER;
        actor->lastHitByPlayerIndex = playerIndex;
        actor->flags.p = ACTOR_FLAG_TICK_ALWAYS | ACTOR_FLAG_ANIMATION_PLAYING |
                         ACTOR_FLAG_COLLISION_PASSIVE | ACTOR_FLAG_ALWAYS_VISIBLE;
        actor->oam.objMode = 0;
        actor->oam.colors256 = 0;
        actor->oam.bgPriority = 0;
        actor->tickCallback = actor_corruptionMeter_tick;

        // Start outside the frame range so the first visible tick selects an animation.
        actor->variant = CORRUPTION_METER_FRAME_COUNT;
        actor->actionStateTimer = 0;
        actor->field_0x54 = 25;
        actor_applyTypeDefaults(actor);
    }

    return actor;
}

/**
 * Update the corruption meter and summon Nazgul while the global corruption tier is highest.
 * The summon timer runs even when this player's meter is hidden.
 *
 * @romaddress 0x080296fc
 */
void actor_corruptionMeter_tick(struct Actor *actor)
{
    u32 playerIndex = actor->lastHitByPlayerIndex;

    if (playerIndex == ACTIVE_PLAYER_INDEX && PLAYER(playerIndex).corruption != 0)
    {
        s32 frame = hud_barFrame(PLAYER(playerIndex).corruption, CORRUPTION_MAX,
                                 CORRUPTION_METER_FRAME_COUNT - 1);

        if (frame != actor->variant)
        {
            actor->variant = frame;
            sprite_setAnimation(actor, &CorruptionMeterAnimations[frame]);
        }
        actor->flags.p |= ACTOR_FLAG_RENDER;
    }
    else
    {
        actor->flags.p &= ~ACTOR_FLAG_RENDER;
    }

    if ((g_GameFlags.p & GAME_FLAG_CORRUPTION_TIER_3) && g_NazgulCount < CORRUPTION_NAZGUL_LIMIT)
    {
        if (actor->actionStateTimer-- <= 0)
        {
            Actor *player;

            if (g_CurrentMissionId == MISSION_CRACK_OF_DOOM_EDGE_OF_VOLCANO)
            {
                actor->actionStateTimer = CORRUPTION_NAZGUL_VOLCANO_INTERVAL;
            }
            else
            {
                actor->actionStateTimer = CORRUPTION_NAZGUL_INTERVAL;
            }

            player = PLAYER(playerIndex).ownerActor;
            if (g_CurrentMissionId != MISSION_WEATHERTOP_TOWER)
            {
                Vector2Fp16 *position = &player->coords;
                fp16_16 y = position->y;

                actor_nazgul_create(position->x, y);
            }
        }
    }
    else
    {
        actor->actionStateTimer = CORRUPTION_NAZGUL_INITIAL_DELAY;
    }
}

/**
 * Clear both players' corruption meter pointers without freeing the actors or resetting other HUD
 * state.
 *
 * @romaddress 0x08029804
 */
void hud_removeCorruptionMeters(void)
{
    u8 playerIndex;

    for (playerIndex = 0; playerIndex < 2; playerIndex++)
    {
        HUD.corruptionMeter = NULL;
    }
}

/**
 * Draw the player's HP bar when visible and clear its redraw flag even if drawing is suppressed.
 *
 * @romaddress 0x08029828
 */
void hud_drawHpBar(u32 playerIndex)
{
    s32 frame = hud_getBarFrame(PLAYER(playerIndex).currentHp,
                                PLAYER_STAT(playerIndex, STAT_MAX_HP), HUD_HP_BAR_LAST_FRAME);

    if (HUD_CAN_DRAW)
    {
        gfx_loadBgAsset(0, HudHpBarBgAssets[frame], 0x28, 0, 3, 0x12);
    }

    HUD.flags.p &= ~HUD_FLAG_HP_DIRTY;
}

/**
 * Draw the player's spirit bar when visible and clear its redraw flag even if drawing is
 * suppressed.
 *
 * @romaddress 0x080298b8
 */
void hud_drawSpiritBar(u32 playerIndex)
{
    s32 frame =
        hud_getBarFrame(PLAYER(playerIndex).currentSpirit,
                        PLAYER_STAT(playerIndex, STAT_MAX_SPIRIT), HUD_SPIRIT_BAR_LAST_FRAME);

    if (HUD_CAN_DRAW)
    {
        gfx_loadBgAsset(0, HudSpiritBarBgAssets[frame], 0x30, 0, 0x13, 0x12);
    }

    HUD.flags.p &= ~HUD_FLAG_SPIRIT_DIRTY;
}

/**
 * Quantize a resource fraction into a HUD bar frame.
 *
 * @param maximum Positive full-bar value.
 * @param lastFrame Inclusive index of the full-bar frame.
 * @return A frame in 0..lastFrame, with nonpositive values mapping to 0.
 *
 * @romaddress 0x08029948
 */
s32 hud_getBarFrame(s32 value, s32 maximum, u8 lastFrame)
{
    return hud_barFrame(value, maximum, lastFrame);
}
