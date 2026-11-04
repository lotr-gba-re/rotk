#include "combat.h"
#include "item.h"
#include "rng.h"
#include "sfx.h"
#include "variables.h"

static bool recordIsFragile(const ItemStatRecord *record)
{
    return (record->stat0 == STAT_FRAGILE && record->val0 != 0) ||
           (record->stat1 == STAT_FRAGILE && record->val1 != 0) ||
           (record->stat2 == STAT_FRAGILE && record->val2 != 0) ||
           (record->stat3 == STAT_FRAGILE && record->val3 != 0);
}

static bool isFragile(Item item)
{
    if (ITEM_TYPE(item) == ITEM_TYPE_EMPTY)
    {
        return FALSE;
    }
    return recordIsFragile(&ITEM_BASE(item)) ||
           (ITEM_HAS_PREFIX(item) && ITEM_TYPE(item) != ITEM_TYPE_ARROW &&
            recordIsFragile(&ITEM_PREFIX(item))) ||
           (ITEM_HAS_SUFFIX(item) && recordIsFragile(&ITEM_SUFFIX(item)));
}

static s32 pickSlot(s32 playerIndex, Item mainHand, Item offhand)
{
    if ((PLAYER(playerIndex).combatFlags.p & PLAYER_COMBAT_FLAG_MAIN_HAND_WEAPON) &&
        isFragile(mainHand))
    {
        return INVENTORY_SLOT_MAINHAND;
    }
    if ((PLAYER(playerIndex).combatFlags.p & PLAYER_COMBAT_FLAG_OFFHAND_WEAPON) &&
        isFragile(offhand))
    {
        return INVENTORY_SLOT_OFFHAND;
    }
    return -1;
}

/**
 * Roll to proc the Fragile equipment effect and break the eligible weapon.
 *
 * REPLACES (whole function): combat_fragileOnKill @0x08011608.
 */
void fragile_onKill(s32 playerIndex)
{
    Item mainHand = PLAYER(playerIndex).inventory.slots.mainhand;
    Item offhand = PLAYER(playerIndex).inventory.slots.offhand;

    if (rng_rollRange(1, 100) < FRAGILE_PROC_PERCENT)
    {
        // CHANGE START: Recognize all stat slots without falling back to a backpack item.
        s32 slot = pickSlot(playerIndex, mainHand, offhand);

        if (slot < 0)
        {
            return;
        }
        // CHANGE END
        item_deleteFromInventory(slot, playerIndex);
        sfx_play(SFX_COMBAT_ITEM_BREAK);
    }
}
