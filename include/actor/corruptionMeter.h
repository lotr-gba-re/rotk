#pragma once

#include "types.h"

struct Actor;

#define CORRUPTION_METER_FRAME_COUNT 10
#define CORRUPTION_NAZGUL_LIMIT 8
#define CORRUPTION_NAZGUL_INITIAL_DELAY 60
#define CORRUPTION_NAZGUL_INTERVAL 120
#define CORRUPTION_NAZGUL_VOLCANO_INTERVAL 20

struct Actor *actor_corruptionMeter_create(u32 playerIndex);
void actor_corruptionMeter_tick(struct Actor *actor);
