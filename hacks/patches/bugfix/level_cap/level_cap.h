#pragma once

#if !HACK_bugfix_level_cap
#error "level_cap.h requires the bugfix/level_cap patch"
#endif

#define LEVEL_CAP_MAX_LEVEL 52
#define LEVEL_CAP_MAX_LEVEL_INDEX (LEVEL_CAP_MAX_LEVEL - 1)
