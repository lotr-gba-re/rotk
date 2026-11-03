#include "input.h"
#include "player.h"
#include "variables.h"

/**
 * Advance Legolas's bow charge and start Overdraw with ordinary or unique bows.
 *
 * REPLACES (whole function): player_tickOverdrawCharge @0x08025cbc.
 */
s32 uniqueWeapon_tickOverdrawCharge(s32 playerIndex, Actor *actor)
{
    Item mainHand = PLAYER(playerIndex).inventory.slots.mainhand;
    Player *player = &PLAYER(playerIndex);

    if (player->heroId == HERO_ID_LEGOLAS && (PLAYER_KEYS_CURRENT(playerIndex) & B_BUTTON))
    {
        s16 frames = ++player->bowHoldFrames;

        // CHANGE START: Check for bow family so unique bows also work for Overdraw
        if (frames >= OVERDRAW_CHARGE_FRAMES &&
            actor->actionState != ACTOR_STATE_LEGOLAS_OVERDRAW &&
            mainHand.d.itemType != ITEM_TYPE_EMPTY &&
            ITEM_BASE_METADATA(mainHand).flags.d.familyBow)
        // CHANGE END
        {
            HeroId hero;

            actor->velocity.x = 0;
            actor->velocity.y = 0;
            actor->flags.p |= ACTOR_FLAG_ANIMATION_PLAYING;
            actor->as.combat.requestedPose = 0;
            hero = player->heroId;
            actor->as.combat.head.player.animationBank = (void *)HeroMeleeAnimationBanks[hero];
            player->bowHoldFrames = 0;
            return ACTOR_STATE_LEGOLAS_OVERDRAW;
        }
    }
    return -1;
}
