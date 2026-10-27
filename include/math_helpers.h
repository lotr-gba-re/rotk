#pragma once

#include "math.h"

/** Componentwise a - b. */
static inline Vector2Int math_vector2_diff(Vector2Int a, Vector2Int b)
{
    Vector2Int d = a;

    d.x -= b.x;
    d.y -= b.y;
    return d;
}

/** Componentwise absolute value. */
static inline Vector2Int math_vector2_abs(Vector2Int v)
{
    v.x = ABS(v.x);
    v.y = ABS(v.y);
    return v;
}
