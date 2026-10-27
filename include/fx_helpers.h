#pragma once

#include "actor.h"
#include "fx.h"

/** Anchor the emitter's world position on the actor's current animation frame. */
static inline void fx_setEmitterPosition(FxEmitter *emitter, Actor *actor, Vector2Fp16 *out)
{
    // Raw frame offsets become fp16_16 after scaling.
    actor_getAnimationFrame(actor, (u32 *)out);
    out->x = actor->coords.x;
    out->y = actor->coords.y - (out->y << 15);
    emitter->position = *out;
}
