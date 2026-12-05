#pragma once

#include "gfx.h"
#include "types.h"

struct Actor;

#define HUD_HP_BAR_LAST_FRAME 30
#define HUD_SPIRIT_BAR_LAST_FRAME 30
#define HUD_XP_BAR_LAST_FRAME 29

// Packed HudFlags masks.
enum HudFlag
{
    HUD_FLAG_LOOT_TEXT = 1 << 0,  // Loot text claimed for this frame.
    HUD_FLAG_TEXT_DIRTY = 1 << 1, // Redraw contextual text.
    HUD_FLAG_TEXT_CLEARED = 1 << 2,
    HUD_FLAG_HP_DIRTY = 1 << 3,     // HP changed
    HUD_FLAG_SPIRIT_DIRTY = 1 << 4, // spirit changed
    HUD_FLAG_XP_DIRTY = 1 << 5,     // XP changed
    HUD_FLAG_6 = 1 << 6,

    // Refresh the skill panel's content and restart its display timer.
    HUD_FLAG_SKILL_PANEL_DIRTY = 1 << 7,

    // The skill panel displays the unspent-points graphic instead of an active skill icon.
    HUD_FLAG_UNSPENT_POINTS = 1 << 8,
    HUD_FLAG_SKILL_UNAVAILABLE = 1 << 9,

    HUD_FLAG_POISON = 1 << 10,
    HUD_FLAG_FEAR = 1 << 11,
    HUD_FLAG_STATUS_PALETTE_DIRTY = 1 << 12,
    HUD_FLAG_NEAR_MISSION_WARP = 1 << 13,
    HUD_FLAG_SHOW_ARROW_COUNT = 1 << 14,
    HUD_FLAG_SHOW_BOSS_HEALTH = 1 << 15,
    HUD_FLAG_SHOW_KINGSFOIL_COUNT = 1 << 16,

    // Contextual text claimed for this frame.
    HUD_FLAG_CONTEXT_TEXT = 1 << 18,
};

// Packed and decoded HUD flags.
typedef union HudFlags {
    u32 p;

    struct
    {
        u32 lootText : 1;           // Loot text claimed for this frame.
        u32 textDirty : 1;          // Redraw contextual text.
        u32 textCleared : 1;        // Contextual text background is clear.
        u32 hpDirty : 1;            // 1 << 3: HP changed
        u32 spiritDirty : 1;        // 1 << 4: spirit changed
        u32 xpDirty : 1;            // 1 << 5: XP changed
        u32 field_bit_6 : 1;        // 1 << 6
        u32 skillPanelDirty : 1;    // 1 << 7: refresh skill panel content and timer
        u32 unspentPoints : 1;      // 1 << 8: skill panel shows unspent points
        u32 skillUnavailable : 1;   // 1 << 9
        u32 poison : 1;             // 1 << 10
        u32 fear : 1;               // 1 << 11
        u32 statusPaletteDirty : 1; // 1 << 12
        u32 nearMissionWarp : 1;    // 1 << 13
        u32 showArrowCount : 1;     // 1 << 14
        u32 showBossHealth : 1;     // 1 << 15
        u32 showKingsfoilCount : 1; // 1 << 16
        u32 field_bit_17 : 1;       // 1 << 17
        u32 contextText : 1;        // Contextual text claimed for this frame.
        u32 field_bit_19 : 1;       // 1 << 19
        u32 field_bit_20 : 1;       // 1 << 20
        u32 field_bit_21 : 1;       // 1 << 21
        u32 field_bit_22 : 1;       // 1 << 22
        u32 field_bit_23 : 1;       // 1 << 23
        u32 field_bit_24 : 1;       // 1 << 24
        u32 field_bit_25 : 1;       // 1 << 25
        u32 field_bit_26 : 1;       // 1 << 26
        u32 field_bit_27 : 1;       // 1 << 27
        u32 field_bit_28 : 1;       // 1 << 28
        u32 field_bit_29 : 1;       // 1 << 29
        u32 field_bit_30 : 1;       // 1 << 30
        u32 field_bit_31 : 1;       // 1 << 31
    } d;
} HudFlags;

typedef enum HudSkillPanelState
{
    HUD_SKILL_PANEL_IDLE = 0,
    HUD_SKILL_PANEL_REVEALING = 1,
    HUD_SKILL_PANEL_SHOWING = 2,
    HUD_SKILL_PANEL_RETRACTING = 3,
    // Draw the unspent-points graphic, then return to idle.
    HUD_SKILL_PANEL_DRAW_UNSPENT_POINTS = 4,
} __attribute__((packed)) HudSkillPanelState;

// Per-player HUD state, including loot text and the active skill panel.
typedef struct Hud
{
    // Embedded tilemap for the contextual text background.
    const BgTilemap *textBackgroundMap;

    // Text for nearby loot or an interactable object.
    char *text;

    // Decode and format buffer for contextual text.
    char textBuffer[100];

    struct Actor *corruptionMeter;

    HudFlags flags;

    // Frame countdown. Underflow to 0xffff advances the phase or animation.
    u16 skillPanelTimer;

    HudSkillPanelState skillPanelState;

    // Skill panel animation step, 0 hidden through 4 revealed.
    u8 skillPanelFrame;

    // Font color bias for HUD and item-info text (HUD_TEXT_COLOR_*).
    u8 textColor;

    // Countdown for the temporary arrow or kingsfoil count.
    u8 indicatorTimer;
    u8 field_0x7a[2];
} Hud;
#define PLAYER_HUD(playerIndex) (g_PlayerHuds[(playerIndex)])

// Font palette-index biases. Nonzero glyph samples add 1..3 to the bias.
// Gameplay names describe the normal HUD palette. Poison and fear recolor its red/blue groups.
enum HudTextColorGameplay
{
    HUD_TEXT_COLOR_GAMEPLAY_WHITE = 0,
    HUD_TEXT_COLOR_GAMEPLAY_YELLOW = 1,
    HUD_TEXT_COLOR_GAMEPLAY_RED = 6,
    HUD_TEXT_COLOR_GAMEPLAY_BLUE = 9,
    HUD_TEXT_COLOR_GAMEPLAY_GREEN = 12,
};

// Item-info text colors in ShopPalette.
enum HudTextColorMenu
{
    HUD_TEXT_COLOR_MENU_YELLOW = 3,
    HUD_TEXT_COLOR_MENU_RED = 6,
    HUD_TEXT_COLOR_MENU_GREEN = 9,
    HUD_TEXT_COLOR_MENU_BLUE = 12,
};

void hud_init(u32 playerIndex, bool deferRedraw);
void hud_tick(s32 playerIndex);
void hud_drawXpBar(u32 playerIndex);
void hud_drawIndicator(u32 playerIndex);
void hud_tickSkillPanel(u32 playerIndex);
void hud_updateSkillPalette(u32 playerIndex);
void hud_updateStatusPalette(u32 playerIndex);
void hud_drawText(u32 playerIndex);
void hud_removeCorruptionMeters(void);
void hud_drawHpBar(u32 playerIndex);
void hud_drawSpiritBar(u32 playerIndex);
s32 hud_getBarFrame(s32 value, s32 maximum, u8 lastFrame);
