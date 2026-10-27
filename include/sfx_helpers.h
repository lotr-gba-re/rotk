#pragma once

#include "sfx.h"

/**
 * Music mode stamped into g_UnknownMusic_0300765c after starting a song.
 * The mission-dependent selection collapsed to a single value: both arms yield 8.
 */
static inline u8 sfx_musicModeForMission(u32 missionId)
{
    if (missionId == 0)
    {
        return 8;
    }
    return 8;
}
