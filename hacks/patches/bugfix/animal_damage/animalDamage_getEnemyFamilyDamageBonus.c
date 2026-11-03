#include "combat.h"
#include "enemy.h"
#include "variables.h"

/**
 * Get a player's family-specific damage bonus against an enemy type, adding the damage-to-animals
 * bonus for every animal family on top of the family-specific bonus.
 *
 * REPLACES (whole function): combat_getEnemyFamilyDamageBonus @0x08011488.
 */
u16 animalDamage_getEnemyFamilyDamageBonus(s32 playerIndex, u8 enemyType)
{
    EnemyFamily family = EnemyTypeInfos[enemyType].family;
    u16 bonus = 0;

    // CHANGE START: Apply the animal bonus once to wargs, crebain,
    //               and enemies explicitly tagged as animals.
    if (family == ENEMY_FAMILY_ANIMALS || family == ENEMY_FAMILY_WARGS ||
        family == ENEMY_FAMILY_CREBAIN)
    {
        bonus += PLAYER_STAT(playerIndex, STAT_DAMAGE_TO_ANIMALS);
    }
    // CHANGE END

    switch (family)
    {
    case ENEMY_FAMILY_CREBAIN:
        bonus += PLAYER_STAT(playerIndex, STAT_DAMAGE_TO_CREBAIN);
        break;
    case ENEMY_FAMILY_WARGS:
        bonus += PLAYER_STAT(playerIndex, STAT_DAMAGE_TO_WARGS);
        break;
    case ENEMY_FAMILY_ORCS:
        bonus += PLAYER_STAT(playerIndex, STAT_DAMAGE_TO_ORCS);
        break;
    case ENEMY_FAMILY_URUKHAI:
        bonus += PLAYER_STAT(playerIndex, STAT_DAMAGE_TO_URUKHAI);
        break;
    case ENEMY_FAMILY_NAZGUL:
        bonus += PLAYER_STAT(playerIndex, STAT_DAMAGE_TO_NAZGUL);
        break;
    default:
        break;
    }
    return bonus;
}
