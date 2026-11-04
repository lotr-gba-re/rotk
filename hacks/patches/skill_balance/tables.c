#include "skill.h"
#include "stats.h"
#include "tablepatch.h"

TABLE_ENTRY(PassiveSkill, PassiveSkills, PASSIVE_SKILL_SPIRIT_OF_MIDDLE_EARTH) = {
    .records =
        {
            // Percent-based spirit regeneration is bugged and only works in 100% increments.
            // A flat bonus is easier to balance and makes lower skill levels useful.
            {.statIndex = STAT_SPIRIT_REGEN, .perLevel = {1, 1, 1, 1, 1}},
            {.statIndex = STAT_NONE},
            {.statIndex = STAT_NONE},
        },
    .tier = PASSIVE_SKILL_TIER_2,
    .initialRequiredLevel = 6,
    .maxLevel = 5,
};
