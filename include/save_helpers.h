#pragma once

#include "save.h"

// Calculate a halfword checksum over the given data.
static inline u16 save_checksum16Inline(const u16 *data, u32 numBytes)
{
    u16 sum = 0;
    s32 words;

    for (words = numBytes / sizeof(u16); words > 0; words--)
    {
        sum += *data++;
    }

    return sum;
}
