#include "actor.h"
#include "game.h"
#include "item.h"
#include "loot.h"
#include "player.h"
#include "scene.h"
#include "scene/backpack.h"
#include "sfx.h"
#include "variables.h"

/**
 * Equip a backpack item, preserving displaced hand items' removal slots.
 *
 * @return TRUE on success, FALSE when the item cannot be equipped.
 *
 * REPLACES (whole function): item_equipFromBackpack @0x0802bdb4.
 */
bool heroStats_equipFromBackpack(u8 backpackSlot, u8 playerIndex)
{
    Item item = PLAYER(playerIndex).inventory.array[backpackSlot];
    u8 inventorySlot = item_getEquipSlot(item.word, playerIndex);
    // CHANGE START: Track the displaced item's original slot for future calculation
    u8 removalSlot = inventorySlot;
    // CHANGE END

    if (INVENTORY_SLOT_IS_EQUIPMENT(inventorySlot))
    {
        if (inventorySlot == INVENTORY_SLOT_MAINHAND)
        {
            if (ITEM_BASE_METADATA(item).flags.p & ITEM_FLAG_TWO_HANDED)
            {
                if (PLAYER(playerIndex).inventory.slots.offhand.d.itemType != ITEM_TYPE_EMPTY &&
                    PLAYER(playerIndex).inventory.slots.mainhand.d.itemType == ITEM_TYPE_EMPTY)
                {
                    // CHANGE: Subtract the displaced offhand's stats as offhand.
                    removalSlot = INVENTORY_SLOT_OFFHAND;
                    item_swapSlots(INVENTORY_SLOT_MAINHAND, INVENTORY_SLOT_OFFHAND, playerIndex);
                }
                else if (PLAYER(playerIndex).inventory.slots.offhand.d.itemType !=
                             ITEM_TYPE_EMPTY &&
                         !item_unequipToBackpack(INVENTORY_SLOT_OFFHAND, playerIndex))
                {
                    if (playerIndex == ACTIVE_PLAYER_INDEX)
                    {
                        sfx_play(SFX_MENU_ERROR);
                    }
                    return 0;
                }
            }
        }
        else if (inventorySlot == INVENTORY_SLOT_OFFHAND)
        {
            item = PLAYER(playerIndex).inventory.slots.mainhand;
            if (ITEM_TYPE(item) != ITEM_TYPE_EMPTY &&
                (ITEM_BASE_METADATA(item).flags.p & ITEM_FLAG_TWO_HANDED))
            {
                // CHANGE: Subtract the displaced two-handed weapon's stats as mainhand.
                removalSlot = INVENTORY_SLOT_MAINHAND;
                item_swapSlots(INVENTORY_SLOT_OFFHAND, INVENTORY_SLOT_MAINHAND, playerIndex);
            }
        }

        item = PLAYER(playerIndex).inventory.array[inventorySlot];
        if (ITEM_TYPE(item) != ITEM_TYPE_EMPTY)
        {
            // CHANGE: Remove stats using the item's slot before the hand swap.
            item_applyAffixStats(item, removalSlot, playerIndex, TRUE);
        }
        item_swapSlots(inventorySlot, backpackSlot, playerIndex);
        item = PLAYER(playerIndex).inventory.array[inventorySlot];
        item_applyAffixStats(item, inventorySlot, playerIndex, FALSE);
        player_updateEquipFlags(playerIndex);
        if (playerIndex == ACTIVE_PLAYER_INDEX && ITEM_BASE_METADATA(item).equipSfx < 0x128)
        {
            sfx_play(ITEM_BASE_METADATA(item).equipSfx);
        }
    }
    else
    {
        if (playerIndex == ACTIVE_PLAYER_INDEX)
        {
            sfx_play(SFX_MENU_ERROR);
        }
        return 0;
    }
    return 1;
}
