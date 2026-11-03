#include "game.h"
#include "math.h"
#include "player.h"
#include "rng.h"
#include "sfx.h"
#include "stats.h"
#include "variables.h"

/**
 * Add delta to a player's corruption meter (clamped to [0, 100]) and re-evaluate the global
 * GAME_FLAG_CORRUPTION_TIER_* bits from the new value. A gain is scaled by
 * STAT_CORRUPTION_RESIST_PERCENT, which amplifies it while negative.
 *
 * REPLACES (whole function): player_addCorruption @0x0802623c.
 */
void corruption_addCorruption(u8 playerIndex, s8 delta)
{
    u16 amount;
    u16 meter;      // meter before the change
    u32 corruption; // meter after the change, which selects the tier

    if (delta > 0)
    {
        s16 resisted;

        if (PLAYER_STAT(playerIndex, STAT_CORRUPTION_RESIST_PERCENT) < 0)
        {
            resisted = math_percentOf(
                delta, (u16)(-PLAYER_STAT(playerIndex, STAT_CORRUPTION_RESIST_PERCENT)));
            amount = resisted + delta;
        }
        else
        {
            resisted = math_percentOf(
                delta, (u16)PLAYER_STAT(playerIndex, STAT_CORRUPTION_RESIST_PERCENT));
            amount = delta - resisted;
        }
        if ((s16)amount > CORRUPTION_GAIN_SFX_MIN)
        {
            sfx_play(SFX_CORRUPTION_GAIN);
        }
    }
    else
    {
        amount = delta;
    }

    meter = PLAYER(playerIndex).corruption;
    amount = meter + amount;
    if ((s16)amount > CORRUPTION_MAX)
    {
        PLAYER(playerIndex).corruption = CORRUPTION_MAX;
    }
    else if ((s16)amount < 0)
    {
        PLAYER(playerIndex).corruption = 0;
    }
    else
    {
        PLAYER(playerIndex).corruption = amount;
    }

    corruption = PLAYER(playerIndex).corruption;
    if (corruption >= CORRUPTION_TIER_3_MIN)
    {
        if (rng_range(0, 5) == 0)
        {
            sfx_play(SFX_CORRUPTION_TIER_3);
        }
        // CHANGE START: Set tiers 1 and 2 even when a gain jumps straight to tier 3.
        g_GameFlags.p |=
            GAME_FLAG_CORRUPTION_TIER_1 | GAME_FLAG_CORRUPTION_TIER_2 | GAME_FLAG_CORRUPTION_TIER_3;
        // CHANGE END
    }
    else if (corruption >= CORRUPTION_TIER_2_MIN)
    {
        // CHANGE START: Set tier 1 even when a gain jumps straight to tier 2.
        g_GameFlags.p =
            (g_GameFlags.p | GAME_FLAG_CORRUPTION_TIER_1 | GAME_FLAG_CORRUPTION_TIER_2) &
            ~GAME_FLAG_CORRUPTION_TIER_3;
        // CHANGE END
    }
    else if (corruption >= CORRUPTION_TIER_1_MIN)
    {
        // CHANGE START: Clear tier 3 when a reduction jumps straight to tier 1.
        g_GameFlags.p = (g_GameFlags.p | GAME_FLAG_CORRUPTION_TIER_1) &
                        ~(GAME_FLAG_CORRUPTION_TIER_2 | GAME_FLAG_CORRUPTION_TIER_3);
        // CHANGE END
    }
    else
    {
        g_GameFlags.p &= ~(GAME_FLAG_CORRUPTION_TIER_1 | GAME_FLAG_CORRUPTION_TIER_2 |
                           GAME_FLAG_CORRUPTION_TIER_3);
    }
}
