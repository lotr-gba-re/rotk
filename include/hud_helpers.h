#pragma once

#include "hud.h"
#include "math.h"

// Quantize a resource fraction into frames 0..lastFrame.
static inline s32 hud_barFrame(s32 value, s32 maximum, u8 lastFrame)
{
    s32 percent = 0;
    s32 frame;

    if (value > 0)
    {
        percent = math_percentage(value, maximum);
    }

    frame = math_percentOf(lastFrame + 1, percent);
    if (frame > lastFrame)
    {
        frame = lastFrame;
    }
    else if (frame < 0)
    {
        frame = 0;
    }

    return frame;
}
