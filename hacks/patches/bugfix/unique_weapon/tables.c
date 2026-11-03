#include "item.h"
#include "tablepatch.h"

// Gimli cannot attack with King Aldazar's Longsword.
TABLE_FIELD(ItemMetadata, UniqueItemFlags, UNIQUE_ID_KING_ALDAZARS_LONGSWORD, flags) = {
    .d =
        {
            .familySword = 1,
            .noPrefix = 1,
            .noSuffix = 1,
            .slotMainhand = 1,
            .slotOffhand = 1,
            .classAragorn = 1,
            .classGandalf = 1,
            .classEowyn = 1,
        },
};
