#pragma once

#include "enemy.h"
#include "loot.h"
#include "rng.h"
#include "save.h"
#include "variables.h"

static inline void loot_downgradeLockedBase(Item *item, UnlockFlags unlockFlags)
{
    if (!(unlockFlags.p & UNLOCK_FLAG_ANCIENT_ITEMS))
    {
        s32 dec = item->d.baseIndex - 1;
        item->d.baseIndex = (u8)dec;
        if ((u8)dec == 0xff)
        {
            item->d.baseIndex = 0;
        }
    }
}

static inline bool loot_rollDropChanceInline(u8 unitType)
{
    s32 roll = rng_rollRange(1, 100);

    if (unitType < LOOT_UNIT_TYPE_CONTAINER)
    {
        roll += EnemyLootInfos[unitType].dropChanceBonus;
    }
    if (roll > LOOT_DROP_THRESHOLD)
    {
        return TRUE;
    }
    return FALSE;
}
