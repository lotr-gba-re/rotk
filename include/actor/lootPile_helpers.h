#pragma once

#include "actor.h"
#include "actor/lootPile.h"
#include "font.h"
#include "hud.h"
#include "item.h"
#include "loot.h"
#include "memory.h"
#include "player.h"
#include "text.h"
#include "variables.h"

/** Decode textId into the player's HUD text buffer. */
static inline void actor_lootPile_setHudText(s32 textId, u32 playerIndex)
{
    PLAYER_HUD(playerIndex).text = text_decodeString(textId, PLAYER_HUD(playerIndex).textBuffer);
}

/**
 * HUD text of a gem or food/herb drop (LOOT_TYPE_GEM_STACK_MIN <= variant <
 * LOOT_TYPE_ITEM_MIN): the band name. A full gem stack first formats its total into
 * "A Pile of @1 Gems".
 */
static inline void actor_lootPile_setHudTextGemsOrFood(Actor *drop, Item item, u32 playerIndex)
{
    if (drop->variant == LOOT_TYPE_GEM_STACK)
    {
        char numberBuffer[16];
        PLAYER_HUD(playerIndex).text =
            text_formatInt(item.gem.value0 + item.gem.value1 + item.gem.value2, numberBuffer);
        font_setTemplateArg0(PLAYER_HUD(playerIndex).text);
    }
    actor_lootPile_setHudText(drop->variant + TEXT_ID_LOOT_NAME_BASE, playerIndex);
}

/** HUD text of an item drop (variant >= LOOT_TYPE_ITEM_MIN): the item's affixed name. */
static inline void actor_lootPile_setHudTextItem(Item item, u32 playerIndex)
{
    memory_memset(PLAYER_HUD(playerIndex).textBuffer, 0,
                  sizeof(PLAYER_HUD(playerIndex).textBuffer));
    PLAYER_HUD(playerIndex).text =
        item_affix_formatName(PLAYER_HUD(playerIndex).textBuffer, item, 0xbf);
}
