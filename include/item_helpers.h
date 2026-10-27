#pragma once

#include "item.h"
#include "player.h"

static inline bool item_hasStatInRecord(const ItemStatRecord *record, u8 statIndex)
{
    return record->stat0 == statIndex || record->stat1 == statIndex || record->stat2 == statIndex ||
           record->stat3 == statIndex;
}

static inline void item_clampCurrentHpSpiritForItem(u8 playerIndex, u8 inventorySlot,
                                                    Item backpackItem)
{
    // TODO: Determine why applying stats for a knife in backpack slot 0
    //       suppresses HP/spirit clamping. Legolas skill?
    if (inventorySlot != INVENTORY_SLOT_BACKPACK_0 || ITEM_TYPE(backpackItem) != ITEM_TYPE_KNIFE)
    {
        player_clampCurrentHpSpirit(playerIndex);
    }
}
