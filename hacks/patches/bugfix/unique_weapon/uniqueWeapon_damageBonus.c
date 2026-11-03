#include "combat.h"
#include "variables.h"

/**
 * Apply weapon damage bonuses by family in both hands.
 *
 * REPLACES (whole function): combat_getFlatDamageBonus @0x08027984.
 */
s32 uniqueWeapon_getFlatDamageBonus(s32 playerIndex)
{
    ItemType offHandType = PLAYER(playerIndex).inventory.slots.offhand.d.itemType;
    u16 damage = 0;

    damage += PLAYER_STAT(playerIndex, STAT_DAMAGE_FLAT);

    // Aragorn's flat damage bonus while wielding two weapons. Seems to be unused.
    if (PLAYER(playerIndex).heroId == HERO_ID_ARAGORN &&
        (PLAYER(playerIndex).combatFlags.p & PLAYER_COMBAT_FLAG_MAIN_HAND_WEAPON) &&
        (PLAYER(playerIndex).combatFlags.p & PLAYER_COMBAT_FLAG_OFFHAND_WEAPON))
    {
        damage += PLAYER_STAT(playerIndex, STAT_ARAGORN_DUAL_WIELD_DAMAGE);
    }

    // Weapon type bonuses for each hand, e.g. +x damage with a shield/blades/axes/bows
    if (offHandType == ITEM_TYPE_SHIELD)
    {
        damage += PLAYER_STAT(playerIndex, STAT_DAMAGE_WITH_SHIELD);
    }

    // CHANGE START: Check for item family to include unique weapons
    {
        u8 slot;

        for (slot = INVENTORY_SLOT_MAINHAND; slot <= INVENTORY_SLOT_OFFHAND; slot++)
        {
            Item item = PLAYER(playerIndex).inventory.array[slot];
            if (item.d.itemType != ITEM_TYPE_EMPTY)
            {
                ItemFlags flags = ITEM_BASE_METADATA(item).flags;

                // Knives, 1H swords, and 2H swords are in familySword
                if (flags.d.familySword)
                {
                    damage += PLAYER_STAT(playerIndex, STAT_DAMAGE_WITH_BLADE);
                }
                else if (flags.d.familyAxe)
                {
                    damage += PLAYER_STAT(playerIndex, STAT_DAMAGE_WITH_AXE);
                }
                else if (flags.d.familyBow)
                {
                    damage += PLAYER_STAT(playerIndex, STAT_DAMAGE_WITH_BOW);
                }
            }
        }
    }
    // CHANGE END

    if (PLAYER_STAT(playerIndex, STAT_LOW_HP_DAMAGE) != 0)
    {
        u32 hpPercent =
            math_percentage(PLAYER(playerIndex).currentHp, PLAYER_STAT(playerIndex, STAT_MAX_HP));
        if (hpPercent <= LOW_HP_BONUS_THRESHOLD_PERCENT)
        {
            damage += PLAYER_STAT(playerIndex, STAT_LOW_HP_DAMAGE);
        }
    }

    if (PLAYER_STAT(playerIndex, STAT_STRENGTH) > STRENGTH_DAMAGE_BASE)
    {
        s16 strength = PLAYER_STAT(playerIndex, STAT_STRENGTH);
        u8 strengthDamage = (strength - STRENGTH_DAMAGE_BASE) / STRENGTH_DAMAGE_STEP;

        damage += strengthDamage;
    }

    return damage;
}
