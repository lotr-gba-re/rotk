#include "actor.h"
#include "actor/lootPile.h"
#include "game.h"
#include "input.h"
#include "item.h"
#include "loot.h"
#include "loot_helpers.h"
#include "player.h"
#include "rng.h"
#include "save.h"
#include "sfx.h"
#include "skill.h"
#include "variables.h"

/**
 * Pick a base item without unique-weapon or carried-passive collection limits.
 *
 * REPLACES (whole function): loot_rollBaseItem @0x0803a844.
 */
u32 itemDrops_rollBaseItem(Item *item, u8 playerIndex)
{
    u32 lootType;
    s32 max;
    s32 roll;
    bool reroll = TRUE;
    u32 entryType = ITEM_TYPE(*item);

    // uniques skip the tier filter: every UniqueItems entry is eligible
    max = UNIQUE_ID_NICKOHARES_FOOT;
    if (entryType != ITEM_TYPE_UNIQUE)
    {
        // highest base item whose tier the current loot tier allows
        for (max = 0; max < (s32)ITEM_TYPE_INFO(*item).baseItemCount; max++)
        {
            if (ITEM_TYPE_INFO(*item).baseItems[max].tier > g_LootTier)
            {
                if (--max < 0)
                {
                    max = 0;
                }
                break;
            }
        }
        if (max >= (s32)ITEM_TYPE_INFO(*item).baseItemCount)
        {
            max = (s32)ITEM_TYPE_INFO(*item).baseItemCount - 1;
        }
    }

    roll = rng_rollRange(0, max);
    item->d.baseIndex = roll;

    // Locked base items (ITEM_FLAG_ANCIENT) require the ancient-items unlock; the unlock
    // flag word differs between solo (save-global) and co-op.
    if ((g_GameFlags.p & GAME_FLAG_COOP_ACTIVE) == 0)
    {
        if (ITEM_BASE_METADATA(*item).flags.p & ITEM_FLAG_ANCIENT)
        {
            loot_downgradeLockedBase(item, g_SaveGlobals.d.unlockFlags);
        }
    }
    else
    {
        if (ITEM_BASE_METADATA(*item).flags.p & ITEM_FLAG_ANCIENT)
        {
            loot_downgradeLockedBase(item, g_CoopUnlockFlags);
        }
    }

    if (item->d.itemType == ITEM_TYPE_KNIFE && item->d.baseIndex == KNIFE_INDEX_SPOON)
    {
        roll = rng_rollRange(1, SPOON_KEEP_ROLL);
        if (roll != SPOON_KEEP_ROLL)
        {
            item->d.baseIndex += 1;
        }
    }

    lootType = ITEM_TYPE_INFO(*item).baseGfx[item->d.baseIndex].lootType;
    if (item->d.itemType == ITEM_TYPE_UNIQUE)
    {
        // Each unique band has its own 1-in-N keep roll.
        if (item->d.baseIndex < UNIQUE_WEAPON_BAND_END)
        {
            roll = rng_rollRange(1, UNIQUE_WEAPON_KEEP_ROLL);
            // CHANGE (duplicates): Removed the uniqueWeaponsCollected test.
            if (roll == UNIQUE_WEAPON_KEEP_ROLL)
            {
                reroll = FALSE;
            }
        }
        else if (item->d.baseIndex < UNIQUE_CARRIED_PASSIVE_BAND_END)
        {
            roll = rng_rollRange(1, UNIQUE_CARRIED_PASSIVE_KEEP_ROLL);
            // CHANGE (duplicates): Removed the Orc Drum/Head exception and
            // uniquePassivesCollected test.
            if (roll == UNIQUE_CARRIED_PASSIVE_KEEP_ROLL)
            {
                return lootType;
            }
        }
        else if (item->d.baseIndex < UNIQUE_ITEM_COUNT)
        {
            // Repeatable uniques: keep roll only, no ownership check.
            roll = rng_rollRange(1, UNIQUE_REPEATABLE_KEEP_ROLL);
            if (roll == UNIQUE_REPEATABLE_KEEP_ROLL)
            {
                return lootType;
            }
        }
        else
        {
            // Past the UniqueItems table: a 1-in-ENT_WATER_KEEP_ROLL roll picks Ent Water,
            // kept only while the player lacks it. Any other roll picks a random rune, kept
            // only if the player has not collected it yet.
            roll = rng_rollRange(1, ENT_WATER_KEEP_ROLL);
            if (roll == ENT_WATER_KEEP_ROLL)
            {
                if (!(PLAYER(playerIndex).statusFlags.p & PLAYER_STATUS_FLAG_ENT_WATER))
                {
                    reroll = FALSE;
                    lootType = LOOT_TYPE_ENT_WATER;
                }
            }
            else
            {
                roll = rng_rollRange(0, RUNE_COUNT - 1);
                if (!((PLAYER(playerIndex).runes.p >> roll) & 1))
                {
                    item->d.baseIndex = (u8)roll;
                    reroll = FALSE;
                    lootType = LOOT_TYPE_RUNE;
                }
            }
        }

        if (reroll)
        {
            // Not kept: replace with an Orc Head, an Orc Drum, or a gem stack.
            roll = rng_rollRange(1, 100);
            if (roll < UNIQUE_REROLL_ORC_HEAD_MAX)
            {
                item->d.baseIndex = UNIQUE_ID_ORC_HEAD;
                lootType = LOOT_TYPE_UNIQUE_ORC_HEAD;
            }
            else if (roll < UNIQUE_REROLL_ORC_DRUM_MAX)
            {
                item->d.baseIndex = UNIQUE_ID_ORC_DRUM;
                lootType = LOOT_TYPE_UNIQUE_ORC_DRUM;
            }
            else
            {
                // Fall back to a scaled gem stack: mark the slot empty, pack the value.
                item->d.itemType = ITEM_TYPE_EMPTY;
                roll = loot_scaleGemDrop(item->d.baseIndex, playerIndex);
                roll += UNIQUE_REROLL_GEM_BONUS;
                loot_setGemStackValue(&item->gem, roll);
                lootType = LOOT_TYPE_GEM_STACK;
            }
        }
    }
    else if (item->d.itemType == ITEM_TYPE_ARROW)
    {
        // Arrows carry their quantity in the prefixIndex byte.
        s32 roll = rng_rollRange(ARROW_DROP_STACK_MIN, ARROW_DROP_STACK_MAX);
        item->d.prefixIndex = (u8)roll;
    }

    return lootType;
}

/**
 * Handle ground pickups without unique-item collection limits.
 * Foraging herbs restore HP and Spirit from the skill table.
 *
 * REPLACES (whole function): actor_lootPile_trigger @0x0802f580.
 */
void itemDrops_trigger(Actor *drop, Actor *playerActor)
{
    Item item = drop->as.lootPile.item;
    u32 playerIndex = playerActor->as.combat.playerIndex;

    if (playerActor->type != 0)
    {
        return;
    }
    if ((PLAYER_KEYS_PRESSED(playerIndex) & R_BUTTON) == 0)
    {
        return;
    }
    if (drop->as.lootPile.standingFlags[playerIndex] == 0)
    {
        return;
    }
    if (drop->behaviorState == LOOT_DROP_PICKED_UP)
    {
        return;
    }

    // CHANGE (duplicates): Removed tracker-based rejection of unique weapons
    // and carried passives.

    switch (drop->variant)
    {
    case LOOT_TYPE_GEM_STACK_MIN:
    case LOOT_TYPE_GEM_STACK: {
        u32 gems = PLAYER(playerIndex).gems + item.gem.value0 + item.gem.value1 + item.gem.value2;
        if (gems > 0xfffe)
        {
            PLAYER(playerIndex).gems = 0xffff;
        }
        else
        {
            PLAYER(playerIndex).gems = gems;
        }
        sfx_play(SFX_GEM_PICKUP);
        break;
    }
    case LOOT_TYPE_FRUIT:
        actor_lootPile_eatFood(playerIndex, 25);
        break;
    case LOOT_TYPE_MUSHROOMS:
        actor_lootPile_eatFood(playerIndex, 40);
        player_addSpirit(playerIndex, 60);
        break;
    case LOOT_TYPE_DRIED_KINGSFOIL:
        if (PLAYER(playerIndex).kingsfoilHerbs.dried < 10)
        {
            PLAYER(playerIndex).kingsfoilHerbs.dried++;
        }
        else
        {
            player_addHp(playerIndex, 25, FALSE);
        }
        sfx_play(SFX_HERB_PICKUP);
        break;
    case LOOT_TYPE_FRESH_KINGSFOIL:
        if (PLAYER(playerIndex).kingsfoilHerbs.fresh < 10)
        {
            PLAYER(playerIndex).kingsfoilHerbs.fresh++;
        }
        else
        {
            player_addHp(playerIndex, 75, FALSE);
        }
        sfx_play(SFX_HERB_PICKUP);
        break;
    case LOOT_TYPE_LEMBAS_BREAD:
        actor_lootPile_eatFood(playerIndex, 75);
        break;
    case LOOT_TYPE_LEGOLAS_HERB_LVL_1:
    case LOOT_TYPE_LEGOLAS_HERB_LVL_2:
    case LOOT_TYPE_LEGOLAS_HERB_LVL_3:
    case LOOT_TYPE_LEGOLAS_HERB_LVL_4:
    case LOOT_TYPE_LEGOLAS_HERB_LVL_5:
        // CHANGE START (Foraging):
        // Read the herb values from the skill table instead of hardcoding them.
        // This allows easier changes to the values in the future
        {
            const ActiveSkill *skill = &ActiveSkillsLegolas[ACTIVE_SKILL_LEGOLAS_FORAGING];
            u8 herbLevel = drop->variant - LOOT_TYPE_LEGOLAS_HERB_LVL_1 + 1;
            s16 hp = skill->values[0].base;
            s16 spirit = skill->values[1].base;
            u8 level;

            for (level = 0; level < herbLevel; level++)
            {
                hp += skill->values[0].perLevel[level];
                spirit += skill->values[1].perLevel[level];
            }
            player_addHp(playerIndex, hp, FALSE);
            player_addSpirit(playerIndex, spirit);
            sfx_play(SFX_EAT_FOOD);
        }
        break;
        // CHANGE END
    case LOOT_TYPE_ENT_WATER:
        if ((PLAYER(playerIndex).statusFlags.p & PLAYER_STATUS_FLAG_ENT_WATER) == 0)
        {
            PLAYER(playerIndex).statusFlags.d.entWater = 1;
            sfx_play(SFX_GEM_PICKUP);
            break;
        }
        sfx_play(SFX_PICKUP_DENIED);
        return;
    case LOOT_TYPE_RUNE: {
        Player *players = g_PlayerGlobals.players;
        Player *player = &players[playerIndex];
        u16 runes = player->runes.p;
        s32 shiftedRunes;
        u8 runeIndex;
        u32 shifted;
        u32 one;
        // the rune index is item.d.baseIndex
        item.word <<= 16;
        runeIndex = item.word >> 24;
        shiftedRunes = runes >> runeIndex;
        one = 1;
        if ((shiftedRunes & one) == 0)
        {
            shifted = one << runeIndex;
            runes |= shifted;
            player->runes.p = runes;
            sfx_play(SFX_GEM_PICKUP);
            break;
        }
        sfx_play(SFX_PICKUP_DENIED);
        return;
    }
    default:
        // scripted pickups (kinds 8..0xc) and item kinds
        sfx_play(SFX_ITEM_PICKUP);
        break;
    }

    drop->behaviorState = LOOT_DROP_PICKED_UP;
    drop->lastHitByPlayerIndex = playerIndex;
}
