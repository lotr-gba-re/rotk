#include "player.h"
#include "skill.h"
#include "variables.h"

/**
 * Rebuild only the passive skill slots.
 *
 * REPLACES (whole function): skill_passive_applyAllLevels @0x08045058.
 */
void heroStats_applyAllLevels(u8 playerIndex)
{
    s32 slot;

    // CHANGE START: Fix off-by-one error in loop condition
    for (slot = 0; slot < HERO_PASSIVE_SKILL_COUNT; slot++)
    // CHANGE END
    {
        if (PLAYER(playerIndex).passiveSkillLevelsApplied[slot] != 0)
        {
            skill_passive_applyStatsUpToLevel(playerIndex, slot,
                                              PLAYER(playerIndex).passiveSkillLevelsApplied[slot]);
        }
    }
}
