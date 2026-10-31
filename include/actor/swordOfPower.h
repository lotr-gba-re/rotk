#pragma once

#include "types.h"

struct Actor;
struct FxEmitter;

typedef struct ActorSwordOfPowerState
{
    u8 field_0x84[4];
    struct FxEmitter *emitter;
    // Flat damage added while the buff is active.
    s16 damageBonus;
    // Buff lifetime in frames.
    s16 duration;
    u8 field_0x90[0x1c];
} ActorSwordOfPowerState;

struct Actor *actor_swordOfPower_create(struct Actor *actor);
void actor_swordOfPower_tick(struct Actor *actor);
