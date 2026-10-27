#pragma once

#include "actor.h"
#include "math.h"

/** Get the distance between two actors. */
static inline s32 actor_distance(Actor *a, Actor *b)
{
    Vector2Int posA;
    Vector2Int posB;
    math_vector2_fromFp16(&a->coords, &posA);
    math_vector2_fromFp16(&b->coords, &posB);
    return math_vector2_distance(posA, posB);
}
