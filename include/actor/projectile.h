#pragma once

#include "types.h"

typedef struct ActorProjectileState
{
    u8 field_0x84[15];
    // Arrow base-item index, or -1 when no arrow stack is equipped.
    s8 arrowIndex;
    u8 field_0x94[24];
} ActorProjectileState;
