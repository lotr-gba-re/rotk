#include "actor/swordOfPower.h"
#include "fx.h"
#include "player.h"
#include "sfx.h"
#include "variables.h"

/**
 * Start Gandalf's Sword of Power buff and its casting effects.
 *
 * REPLACES (whole function): actor_swordOfPower_create @0x08020e10.
 */
struct Actor *uniqueWeapon_createSwordOfPower(struct Actor *actor)
{
    u32 playerIndex = actor->as.combat.playerIndex;
    Item mainhand = PLAYER(playerIndex).inventory.slots.mainhand;
    s32 level = (s8)PLAYER(playerIndex).activeSkillLevels[ACTIVE_SKILL_GANDALF_SWORD_OF_POWER];
    Actor *buff;
    Actor *visual;
    s32 damage;
    s32 duration;

    // CHANGE START: Check for sword family so unique swords also work
    if (mainhand.d.itemType != ITEM_TYPE_EMPTY && ITEM_BASE_METADATA(mainhand).flags.d.familySword)
    {
        buff = fx_spawnOnActor(actor, 15, 8, 1);
    }
    // CHANGE END
    else
    {
        buff = NULL;
        actor->as.combat.actionStateFlags &= ~1;
        actor->actionState = 0x48;
        actor->flags.p |= ACTOR_FLAG_ANIMATION_PLAYING;
    }
    if (buff == NULL)
    {
        return NULL;
    }
    buff->type = 0x59;
    buff->tickCallback = actor_swordOfPower_tick;
    visual = fx_spawnOnActor(actor, 16, 8, 1);
    if (visual != NULL)
    {
        visual->type = 0x5a;
        visual->tickCallback = (ActorCallback)fx_tickAttachment;
    }
    buff->triggerCallbacks[0] = NULL;
    buff->parentActor = actor;
    actor->as.combat.actionStateFlags |= 1;
    damage =
        skill_active_getLeveledValue(playerIndex, ACTIVE_SKILL_GANDALF_SWORD_OF_POWER, 0, level);
    damage += PLAYER_STAT(playerIndex, STAT_RANGED_DAMAGE);
    damage += PLAYER_STAT(playerIndex, STAT_WISDOM);
    duration =
        skill_active_getLeveledValue(playerIndex, ACTIVE_SKILL_GANDALF_SWORD_OF_POWER, 1, level) +
        30;
    buff->as.swordOfPower.damageBonus = damage;
    buff->as.swordOfPower.duration = duration;
    sfx_play(0x56);
    return buff;
}

/**
 * Apply and expire Sword of Power's flat damage bonus and attached effects.
 *
 * REPLACES (whole function): actor_swordOfPower_tick @0x08020f20.
 */
void uniqueWeapon_tickSwordOfPower(struct Actor *actor)
{
    u32 playerIndex = actor->parentActor->as.combat.playerIndex;
    Actor *parent = actor->parentActor;
    u32 status = 0;
    Item mainhand = PLAYER(playerIndex).inventory.slots.mainhand;
    Actor *visual;
    FxEmitter *emitter;

    if (parent->actionState == 0x2d)
    {
        actor->actionState = 4;
    }
    if (actor->actionState == ACTOR_STATE_FX_ATTACHED)
    {
        status = fx_tickAttachment(actor);
    }
    if (status == 1)
    {
        actor->flags.p &= ~(ACTOR_FLAG_PENDING_REMOVE | ACTOR_FLAG_ANIMATION_FRAME_CHANGED);
        actor->actionState = 0x49;
        actor->actionStateTimer = actor->as.swordOfPower.duration;
        PLAYER_STAT(playerIndex, STAT_DAMAGE_FLAT) += actor->as.swordOfPower.damageBonus;
        // CHANGE START: Check the sword family so unique swords get the activation visual.
        if (mainhand.d.itemType != ITEM_TYPE_EMPTY &&
            ITEM_BASE_METADATA(mainhand).flags.d.familySword)
        {
            visual = fx_spawnOnActor(parent, 17, 5, 1);
        }
        // CHANGE END
        else
        {
            visual = NULL;
        }
        if (visual != NULL)
        {
            visual->type = 0x5b;
            visual->tickCallback = (ActorCallback)fx_tickAttachment;
        }
        if (parent->actionState == 0x47)
        {
            parent->actionState = 0x48;
            parent->flags.p |= ACTOR_FLAG_ANIMATION_PLAYING;
        }
        actor->flags.p &= ~ACTOR_FLAG_RENDER;
        emitter = fx_allocEmitter(OBJ_PALETTE_BLUE, 0, FX_PARTICLE_ANIMATION_SPARKLES);
        emitter->target = parent;
        emitter->field_0x28 = 2;
        emitter->field_0x3a = 0;
        emitter->field_0x38 = 1;
        emitter->field_0x2a = 4;
        emitter->field_0x30 = 2;
        emitter->field_0x36 = 4;
        emitter->field_0x37 = actor->facing;
        emitter->field_0x2e |= 0x180;
        emitter->field_0x3c[1] = 30;
        emitter->field_0x3c[0] = 5;
        emitter->field_0x3f = 0;
        actor->as.swordOfPower.emitter = emitter;
    }
    switch (actor->actionState)
    {
    case ACTOR_STATE_UNKNOWN_49:
        if (--actor->actionStateTimer <= 0)
        {
            actor->actionState = 4;
        }
        break;
    case 4:
        actor->flags.p = (actor->flags.p & ~ACTOR_FLAG_RENDER) | ACTOR_FLAG_PENDING_REMOVE |
                         ACTOR_FLAG_ANIMATION_FRAME_CHANGED;
        parent->as.combat.actionStateFlags &= ~1;
        PLAYER_STAT(playerIndex, STAT_DAMAGE_FLAT) -= actor->as.swordOfPower.damageBonus;
        emitter = actor->as.swordOfPower.emitter;
        fx_freeEmitter(emitter);
        break;
    default:
        break;
    }
}

/** Check if the player is holding a sword, including unique swords. */
bool32 uniqueWeapon_hasSword(Actor *actor)
{
    Item mainhand = PLAYER(actor->as.combat.playerIndex).inventory.slots.mainhand;

    return mainhand.d.itemType != ITEM_TYPE_EMPTY &&
           ITEM_BASE_METADATA(mainhand).flags.d.familySword;
}
