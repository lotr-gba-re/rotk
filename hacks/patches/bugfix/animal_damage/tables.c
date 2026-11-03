#include "enemy.h"
#include "skill.h"
#include "stats.h"
#include "tablepatch.h"

// Woodsman grants the damage-to-animals stat.
TABLE_ENTRY(PassiveSkill, PassiveSkills, PASSIVE_SKILL_WOODSMAN) = {
    .records =
        {
            {.statIndex = STAT_DAMAGE_TO_ANIMALS, .perLevel = {2, 3, 2, 3, 2}},
            {.statIndex = STAT_NONE},
            {.statIndex = STAT_NONE},
        },
    .tier = PASSIVE_SKILL_TIER_2,
    .initialRequiredLevel = 5,
    .maxLevel = 5,
};

// Spiders, fly swarms, and mumakil belong to the animals family.
// Wargs and crebain keep their own family tags and also receive the animals bonus.
TABLE_FIELD(EnemyTypeInfo, EnemyTypeInfos, ENEMY_TYPE_FLY_SWARM, family) = ENEMY_FAMILY_ANIMALS;
TABLE_FIELD(EnemyTypeInfo, EnemyTypeInfos, ENEMY_TYPE_SPIDER, family) = ENEMY_FAMILY_ANIMALS;
TABLE_FIELD(EnemyTypeInfo, EnemyTypeInfos, ENEMY_TYPE_SPIDER_RED, family) = ENEMY_FAMILY_ANIMALS;
TABLE_FIELD(EnemyTypeInfo, EnemyTypeInfos, ENEMY_TYPE_SPIDER_GREEN, family) = ENEMY_FAMILY_ANIMALS;
TABLE_FIELD(EnemyTypeInfo, EnemyTypeInfos, ENEMY_TYPE_SPIDER_SMALL, family) = ENEMY_FAMILY_ANIMALS;
TABLE_FIELD(EnemyTypeInfo, EnemyTypeInfos, ENEMY_TYPE_SHELOB, family) = ENEMY_FAMILY_ANIMALS;
TABLE_FIELD(EnemyTypeInfo, EnemyTypeInfos, ENEMY_TYPE_MUMAKIL, family) = ENEMY_FAMILY_ANIMALS;
