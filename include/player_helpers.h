#pragma once

#include "player.h"

/** Subtract HP for damage application: negates damage and forwards to player_addHp. */
static inline void player_subtractHp(u8 playerIndex, s32 damage, bool flinchOnDamage)
{
    player_addHp(playerIndex, -damage, flinchOnDamage);
}

/** Subtract spirit cost from a player's current spirit. */
static inline void player_subtractSpirit(u8 playerIndex, s32 cost)
{
    player_addSpirit(playerIndex, -cost);
}
