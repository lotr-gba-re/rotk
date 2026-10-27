#pragma once

#include "scene/characterStats.h"
#include "text.h"

static inline char *scene_characterStats_formatNonnegative(s32 value, char *buffer)
{
    if (value < 0)
    {
        return text_formatInt(0, buffer);
    }
    return text_formatInt(value, buffer);
}
