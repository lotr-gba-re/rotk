#include "affix_ids.h"
#include "item.h"
#include "mission.h"
#include "tablepatch.h"

// BUG: Starting at Sharkskin reverses the range on Normal and Hard.
// Restore the full nautical prefix band for armor and shields.
TABLE_FIELD(AffixIndexRange, ArmorPrefixRegionRanges, REGION_CORSAIR_FLAGSHIP,
            loIndex) = ARMOR_PREFIX_CORAL;
