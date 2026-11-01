#include "skill.h"
#include "tablepatch.h"

TABLE_FIELD(ActiveSkill, ActiveSkillsLegolas, ACTIVE_SKILL_LEGOLAS_FORAGING, values) = {
    // Preserve vanilla 25 HP per herb tier
    {.base = 0, .perLevel = {25, 25, 25, 25, 25}},
    {.base = 0, .perLevel = {10, 10, 10, 10, 10}},
};
