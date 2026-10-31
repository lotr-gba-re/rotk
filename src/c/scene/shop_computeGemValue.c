#include "item_helpers.h"
#include "scene/shop.h"
#include "stats.h"
#include "variables.h"

/**
 * Get an item's sale value in gems.
 *
 * @romaddress 0x0801f9bc
 */
s32 scene_shop_computeGemValue(Item item)
{
    bool bothAffixes = FALSE;
    bool cheap = FALSE;
    bool valuable = FALSE;
    s16 value = 0;

    if (ITEM_TYPE(item) == ITEM_TYPE_UNIQUE)
    {
        if (item.d.baseIndex == UNIQUE_ID_ORC_DRUM)
        {
            return ORC_DRUM_SALE_VALUE;
        }
        if (item.d.baseIndex == UNIQUE_ID_ORC_HEAD)
        {
            return ORC_HEAD_SALE_VALUE;
        }
    }

    value += ItemGemBaseValues[item.d.itemType];
    value += ITEM_BASE(item).tier * 3;

    if (ITEM_TYPE(item) == ITEM_TYPE_ARROW)
    {
        value += item.d.prefixIndex;
    }
    else if (ITEM_HAS_PREFIX(item))
    {
        value += ITEM_PREFIX(item).tier * 7;
        bothAffixes = TRUE;
    }

    if (ITEM_HAS_SUFFIX(item))
    {
        value += ITEM_SUFFIX(item).tier * 11;
    }
    else
    {
        bothAffixes = FALSE;
    }

    if (bothAffixes)
    {
        value += (ITEM_PREFIX(item).tier + ITEM_SUFFIX(item).tier) * 13;
    }

    if (value <= 0)
    {
        value = 1;
    }

    // BUG: Only affix stat3 is checked, except Cheap on arrow base stat3.
    // Cheap also suppresses Valuable instead of applying both reciprocal factors.
#ifdef BUGFIX
    cheap = item_hasStatInRecord(&ITEM_BASE(item), STAT_CHEAP);
    valuable = item_hasStatInRecord(&ITEM_BASE(item), STAT_VALUABLE);
    if (ITEM_TYPE(item) != ITEM_TYPE_ARROW && ITEM_HAS_PREFIX(item))
    {
        cheap |= item_hasStatInRecord(&ITEM_PREFIX(item), STAT_CHEAP);
        valuable |= item_hasStatInRecord(&ITEM_PREFIX(item), STAT_VALUABLE);
    }
    if (ITEM_HAS_SUFFIX(item))
    {
        cheap |= item_hasStatInRecord(&ITEM_SUFFIX(item), STAT_CHEAP);
        valuable |= item_hasStatInRecord(&ITEM_SUFFIX(item), STAT_VALUABLE);
    }

    // Cancel reciprocal factors before rounding or narrowing.
    if (cheap && valuable)
    {
        cheap = FALSE;
        valuable = FALSE;
    }
#else
    if (ITEM_TYPE(item) == ITEM_TYPE_ARROW)
    {
        if (ITEM_BASE(item).stat3 == STAT_CHEAP)
        {
            cheap = TRUE;
        }
    }
    else
    {
        if (ITEM_HAS_PREFIX(item))
        {
            if (ITEM_PREFIX(item).stat3 == STAT_VALUABLE)
            {
                valuable = TRUE;
            }
            else if (ITEM_PREFIX(item).stat3 == STAT_CHEAP)
            {
                cheap = TRUE;
            }
        }
        if (ITEM_HAS_SUFFIX(item))
        {
            if (ITEM_SUFFIX(item).stat3 == STAT_VALUABLE)
            {
                valuable = TRUE;
            }
            else if (ITEM_SUFFIX(item).stat3 == STAT_CHEAP)
            {
                cheap = TRUE;
            }
        }
    }
#endif
    if (cheap)
    {
        value /= 3;
    }
    else if (valuable)
    {
        value *= 3;
    }
    return value;
}
