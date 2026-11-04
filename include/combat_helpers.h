#pragma once

#include "combat.h"
#include "enemy.h"
#include "fx.h"
#include "rng.h"
#include "sfx.h"
#include "skill.h"
#include "variables.h"

// BUG: An item is considered to be fragile iff stat1 is fragile.
// stat0, stat2, and stat3 are ignored!
#define COMBAT_ITEM_IS_FRAGILE(item) ((ITEM_PREFIX(item)).stat1 == STAT_FRAGILE)

static inline void combat_applyStun(Actor *attacker, Actor *victim, u32 playerIndex, u8 fxArg5)
{
    victim->field_0x64[0] |= 2;
    {
        s32 duration = skill_active_getLeveledValue(playerIndex, ACTIVE_SKILL_UNKNOWN_3, 1,
                                                    PLAYER(playerIndex).activeSkillLevels[3]);
        s32 stunDuration = (s16)duration;
        victim->actionStateTimer = stunDuration;
        fx_attachStatusEffect(attacker, victim, (u16)stunDuration, 0xc, 8, fxArg5, 8);
    }
}

static inline void combat_applyFlinch(Actor *victim, u32 playerIndex, u32 unitType)
{
    victim->hitStunTimer = EnemyTypeInfos[unitType].hitStun;
    victim->actionState = ACTOR_STATE_HURT;
    victim->field_0x64[0] |= 2;
    victim->actionStateTimer = PLAYER_STAT(playerIndex, STAT_FOE_STUN_TIME) + 5;
}

static inline void combat_configBurstFx(Actor *fx, s32 sfx)
{
    fx->type = FX_BURST_UNK_PARAM;
    // fx_tickAttachment returns a value that the tick dispatcher discards
    fx->tickCallback = (ActorCallback)fx_tickAttachment;
    sfx_play(sfx);
}

static inline bool combat_rollNonPlayerCrit(void)
{
    if (rng_rollRange(1, 100) <= NONPLAYER_CRIT_CHANCE_PERCENT)
    {
        return TRUE;
    }
    return FALSE;
}

static inline u8 combat_fragileOnKillPickSlot(s32 playerIndex, Item mainHand, Item offhand)
{
    u8 slot;

    if ((PLAYER(playerIndex).combatFlags.p & PLAYER_COMBAT_FLAG_MAIN_HAND_WEAPON) &&
        COMBAT_ITEM_IS_FRAGILE(mainHand))
    {
        slot = INVENTORY_SLOT_MAINHAND;
    }
    else if ((PLAYER(playerIndex).combatFlags.p & PLAYER_COMBAT_FLAG_OFFHAND_WEAPON) &&
             COMBAT_ITEM_IS_FRAGILE(offhand))
    {
        slot = INVENTORY_SLOT_OFFHAND;
    }
    else
    {
        // White Knives uses this backpack knife without moving it into a hand.
        // Its temporarily applied stats can trigger Fragile.
        // BUG: Unrecognized fragile weapons also destroy unrelated items in this slot.
        slot = INVENTORY_SLOT_BACKPACK_0;
    }
    return slot;
}

static inline void combat_configBurstEmitter(FxEmitter *e, Actor *target)
{
    e->target = target;
    e->field_0x28 = 2;
    e->field_0x3a = 30;
    e->field_0x38 = 1;
    e->field_0x2a = 8;
    e->field_0x30 = 15;
    e->field_0x36 = 3;
    e->field_0x37 = 0;
    e->field_0x2e |= 0x4082;
    e->field_0x3f = 0xff;
}
