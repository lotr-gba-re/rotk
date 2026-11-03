#include "combat.h"
#include "combat_helpers.h"
#include "enemy.h"
#include "fx.h"
#include "fx_helpers.h"
#include "item.h"
#include "math.h"
#include "player_helpers.h"
#include "rng.h"
#include "sfx.h"
#include "skill.h"
#include "variables.h"

/**
 * Resolve a player's melee hit on an enemy: backstab, accuracy, victim evade, shield-bubble
 * absorb, crit roll (forced by Warrior's Pool or Dwarven Rage), damage application, the
 * instakill/stun/knockback state transitions, and on-kill/lifesteal/spirit/burst procs.
 *
 * @return TRUE on a connected hit, FALSE on miss, evade, or an invulnerable victim
 *
 * REPLACES (whole function): combat_resolvePveAttack @0x0800f168.
 */
bool dwarvenRage_resolvePveAttack(Actor *attacker, Actor *victim)
{
    FxEmitter *emitter = NULL;
    u32 playerIndex = attacker->as.combat.playerIndex;
    u32 hitSfx;
    bool crit = FALSE;
    u32 unitType = victim->unitType;
    bool hitPossible = TRUE;
    u32 damage;
    u8 *unitTypePtr;
    Vector2Fp16 out;
    // ACTOR_FLAG_NO_FLINCH bits; the two stun arms reuse it as combat_applyStun's fx argument,
    // where it is 0
    u32 noFlinchFlags;
    Vector2Int diff;

    u8 victimType = unitType;

    if (victimType >= ENEMY_TYPE_ORC_HOPLITE && victimType <= ENEMY_TYPE_ORC_HOPLITE_ELITE &&
        victim->actionState != ACTOR_STATE_UNKNOWN_0E &&
        victim->actionState != ACTOR_STATE_UNKNOWN_08)
    {
        // ENEMY_TYPE_ORC_HOPLITE and ENEMY_TYPE_ORC_HOPLITE_ELITE can only be hit on backstab.
        hitPossible = combat_isBackstab(attacker, victim);
    }

    if (victim->flags.p & ACTOR_FLAG_INVULNERABLE)
    {
        return 0;
    }
    unitTypePtr = &victim->unitType;

    if (hitPossible)
    {
        u16 attackerAccuracy = PLAYER_STAT(playerIndex, STAT_ACCURACY);
        u16 victimDefense = combat_getEnemyDefense(*unitTypePtr);
        if (combat_rollAccuracy(attackerAccuracy, victimDefense))
        {
            if (combat_rollVictimEvade(victim))
            {
                return 0;
            }

            // Gandalf shield-bubble absorbs the whole hit for one enemy record type (type ==
            // 0x26)
            if (victim->type == 0x26)
            {
                damage = (u16)combat_computePveDamage(attacker, victim, crit);
                if (combat_shieldAbsorbsHit(victim, damage))
                {
                    return 0;
                }
            }

            // hit: spawn the basic hit FX on the victim (unless it is a no-FX state)
            if (victim->type != 0x1f && victim->type != 0x23)
            {
                emitter = fx_allocEmitter(OBJ_PALETTE_GREEN, 0, 1);
                emitter->target = victim;
                fx_setEmitterPosition(emitter, victim, &out);
                emitter->field_0x36 = 0;
                emitter->field_0x37 = victim->facing;
                emitter->field_0x2e |= 0x6082;
            }

            // CHANGE START: Dwarven Rage forces critical damage, not just hit effects.
            if (PLAYER(playerIndex).combatFlags.p &
                (PLAYER_COMBAT_FLAG_WARRIORS_POOL | PLAYER_COMBAT_FLAG_DWARVEN_RAGE))
            // CHANGE END
            {
                crit = TRUE;
            }
            else
            {
                crit = combat_rollPercentage(PLAYER_STAT(playerIndex, STAT_CRIT_CHANCE_PERCENT));
            }
            if (crit || (PLAYER(playerIndex).combatFlags.p & PLAYER_COMBAT_FLAG_DWARVEN_RAGE))
            {
                if (victim->type != 0x1f && victim->type != 0x23)
                {
                    emitter->field_0x3a = 0xc;
                    emitter->field_0x38 = 3;
                    emitter->field_0x30 = 0xf;
                }
                sfx_play(EnemySfxSets[unitType].critSfx);
                hitSfx = SFX_COMBAT_CRIT_HIT;
            }
            else
            {
                if (victim->type != 0x1f && victim->type != 0x23)
                {
                    emitter->field_0x3a = 4;
                    emitter->field_0x38 = 1;
                    emitter->field_0x30 = 5;
                }
                hitSfx = (PLAYER(playerIndex).combatFlags.p & PLAYER_COMBAT_FLAG_DAMAGE_TYPE)
                             ? SFX_COMBAT_HIT_SLASH
                             : SFX_COMBAT_HIT_IMPALE;
                sfx_play(EnemySfxSets[*unitTypePtr].hitSfx);
            }

            damage = (u16)combat_computePveDamage(attacker, victim, crit);

            {
                Player *playersBase = g_PlayerGlobals.players;
                Player *player = &playersBase[playerIndex];
                {
                    u8 heroId = player->heroId;

                    // Aragorn instakill proc (STAT_INSTAKILL_CHANCE_PERCENT)
                    if (heroId == HERO_ID_ARAGORN && !(victim->flags.p & ACTOR_FLAG_NO_FLINCH))
                    {
                        if (player->stats[STAT_INSTAKILL_CHANCE_PERCENT] > 0 &&
                            rng_rollRange(0, 100) <= player->stats[STAT_INSTAKILL_CHANCE_PERCENT])
                        {
                            damage = victim->currentHp;
                            emitter->field_0x38 = 0xa;
                            emitter->field_0x3a = 0xc;
                            player->combatFlags.p |= PLAYER_COMBAT_FLAG_XP_DOUBLE;
                            {
                                Actor *fx = fx_spawnOnActor(victim, 0, 3, 0);
                                fx->type = FX_BURST_UNK_PARAM;
                                // fx_tickAttachment returns a value that the tick dispatcher
                                // discards
                                fx->tickCallback = (ActorCallback)fx_tickAttachment;
                            }
                            sfx_play(SFX_COMBAT_INSTAKILL);
                        }
                    }

                    victim->currentHp -= damage;
                    victim->lastHitByPlayerIndex = attacker->as.combat.playerIndex;

                    noFlinchFlags = victim->flags.p;
                    noFlinchFlags &= ACTOR_FLAG_NO_FLINCH;
                }

                if (noFlinchFlags == 0)
                {
                    if (attacker->actionState == ACTOR_STATE_EOWYN_SHIELD_BASH &&
                        victim->currentHp > 0 && actor_isStunnable(victim))
                    {
                        victim->actionState = ACTOR_STATE_STUNNED;
                        combat_applyStun(attacker, victim, playerIndex, noFlinchFlags);
                    }
                    else if (PLAYER_STAT(playerIndex, STAT_KNOCKBACK) != 0 && victim->currentHp > 0)
                    {
                        // knockback proc
                        actor_applyKnockback(victim, attacker,
                                             (u8)PLAYER_STAT(playerIndex, STAT_KNOCKBACK));
                        victim->field_0x64[0] |= 2;
                    }
                    else if (PLAYER_STAT(playerIndex, STAT_IMMOBILIZE) != 0 &&
                             victim->currentHp > 0 && actor_isStunnable(victim))
                    {
                        // immobilize proc
                        if (rng_rollRange(1, 100) < IMMOBILIZE_PROC_PERCENT)
                        {
                            victim->actionState = ACTOR_STATE_STUNNED;
                            victim->field_0x64[0] |= 2;
                            victim->actionStateTimer = IMMOBILIZE_STUN_FRAMES;
                            fx_attachStatusEffect(attacker, victim, IMMOBILIZE_STUN_FRAMES, 0xc, 8,
                                                  0, 8);
                        }
                    }
                    else if (attacker->actionState == ACTOR_STATE_SAM_COOKPOT_SMASH &&
                             actor_isStunnable(victim))
                    {
                        {
                            ActorActionState *actionAddr = &victim->actionState;
                            noFlinchFlags = 0; // combat_applyStun's fx argument
                            *actionAddr = ACTOR_STATE_STUNNED;
                        }
                        combat_applyStun(attacker, victim, playerIndex, noFlinchFlags);
                    }
                    else if (unitType >= ENEMY_TYPE_ORC_WARRIOR_AXE &&
                             unitType <= ENEMY_TYPE_ORC_WARRIOR_ELITE_LONGSWORD &&
                             victim->behaviorState == 0x14 &&
                             (crit || (PLAYER(playerIndex).combatFlags.p &
                                       PLAYER_COMBAT_FLAG_DWARVEN_RAGE)))
                    {
                        victim->actionState = ACTOR_STATE_KNOCKED_DOWN;
                        victim->field_0x64[0] |= 2;
                        {
                            u8 direction = (u8)actor_direction8Toward(attacker, victim);
                            actor_setVelocityFromDirection8(&victim->velocity, victim->flags.p,
                                                            direction, victim->moveSpeed);
                        }
                    }
                    else
                    {
                        // normal flinch, once the hitstun ran out or on the killing blow
                        if (victim->hitStunTimer <= 0 || victim->currentHp <= 0)
                        {
                            combat_applyFlinch(victim, playerIndex, unitType);
                        }
                    }
                }
                else if (unitType != ENEMY_TYPE_SHELOB &&
                         unitType != ENEMY_TYPE_UNUSED_SHELOB_CLONE &&
                         unitType != ENEMY_TYPE_MUMAKIL)
                {
                    if (victim->hitStunTimer <= 0 || victim->currentHp <= 0)
                    {
                        combat_applyFlinch(victim, playerIndex, unitType);
                    }
                }
            }

            if (victim->currentHp < 1)
            {
                if (PLAYER_STAT(playerIndex, STAT_HP_PERCENT_PER_KILL) != 0)
                {
                    u32 heal = math_percentOf(
                        damage, (u16)PLAYER_STAT(playerIndex, STAT_HP_PERCENT_PER_KILL));
                    if (heal == 0)
                    {
                        heal = 1;
                    }
                    player_addHp(playerIndex, (s16)heal, FALSE);
                }
                if (PLAYER_STAT(playerIndex, STAT_HP_PER_KILL) != 0)
                {
                    player_addHp(playerIndex, PLAYER_STAT(playerIndex, STAT_HP_PER_KILL), FALSE);
                }
                if (PLAYER_STAT(playerIndex, STAT_SPIRIT_PER_KILL) != 0)
                {
                    player_addSpirit(playerIndex, PLAYER_STAT(playerIndex, STAT_SPIRIT_PER_KILL));
                }
                if (PLAYER_STAT(playerIndex, STAT_FRAGILE) != 0)
                {
                    combat_fragileOnKill(playerIndex);
                }
                if (PLAYER_STAT(playerIndex, STAT_SUNBURST) != 0)
                {
                    combat_sunburstOnKill(victim);
                }
                if (PLAYER_STAT(playerIndex, STAT_NIGHTBURST) != 0)
                {
                    combat_nightburstOnKill(playerIndex, victim);
                }
            }

            if (PLAYER_STAT(playerIndex, STAT_SPIRIT_PER_HIT) > 0)
            {
                player_addSpirit(playerIndex, PLAYER_STAT(playerIndex, STAT_SPIRIT_PER_HIT));
            }
            if (victim->type != 0x1f && victim->type != 0x23)
            {
                fx_setEmitterPosition(emitter, victim, &out);
                emitter->field_0x28 = 1;
                emitter->field_0x2a = 8;
                emitter->field_0x36 = 1;
                emitter->field_0x37 = attacker->facing;
                emitter->field_0x2e |= 0x6082;
            }
            sfx_play(hitSfx);
            return 1;
        }
    }

    sfx_play(EnemySfxSets[*unitTypePtr].missSfx);
    if (victim->type == 0x1f || victim->type == 0x23)
    {
        return 0;
    }
    emitter = fx_allocEmitter(OBJ_PALETTE_WHITE, 0, 0);
    emitter->target = victim;
    fx_setEmitterPosition(emitter, victim, &out);
    emitter->field_0x28 = 1;
    emitter->field_0x3a = 1;
    emitter->field_0x38 = 2;
    emitter->field_0x2a = 4;
    emitter->field_0x30 = 5;
    emitter->field_0x36 = 3;
    emitter->field_0x20 = 0x10000;
    {
        diff.x = victim->coords.x - attacker->coords.x;
        diff.y = victim->coords.y - attacker->coords.y;
        emitter->field_0x37 = math_vector2_direction8(diff);
    }
    emitter->field_0x2e |= 0x6086;
    return 0;
}

/**
 * Resolve a player-vs-player defended hit (Smeagol backstab / Grueling-difficulty friendly fire):
 * accuracy vs defense, victim avoidance rolls (parry/dodge/riposte, Legolas, shield block),
 * attacker Thornmail backlash, crit, damage, shield-bubble absorb, knockback and SFX.
 * Returns true on a connected hit, false on miss/parry/invulnerable.
 *
 * REPLACES (whole function): combat_resolvePvpAttack @0x0800f8bc.
 */
bool dwarvenRage_resolvePvpAttack(Actor *attacker, Actor *victim)
{
    u32 attackerIndex = attacker->as.combat.playerIndex;
    u32 playerIndex = victim->as.combat.playerIndex;
    FxEmitter *emitter;
    Vector2Fp16 out;
    Vector2Int diff;

    if (victim->flags.p & ACTOR_FLAG_INVULNERABLE)
    {
        return FALSE;
    }

    if (combat_rollAccuracy((u16)PLAYER_STAT(attackerIndex, STAT_ACCURACY),
                            (u16)PLAYER_STAT(playerIndex, STAT_DEFENSE)))
    {
        if (combat_rollAvoidance(STAT_PARRY_PERCENT, playerIndex))
        {
            return FALSE;
        }
        if (combat_rollAvoidance(STAT_DODGE_PERCENT, playerIndex))
        {
            return FALSE;
        }

        if (PLAYER(attackerIndex).heroId == HERO_ID_LEGOLAS &&
            combat_rollAvoidance(STAT_ARROW_PARRY_PERCENT, playerIndex))
        {
            Vector2Fp16 out2;
            Vector2Int diff2;

            emitter = fx_allocEmitter(OBJ_PALETTE_WHITE, 0, 0);
            if (emitter == NULL)
            {
                return FALSE;
            }
            emitter->target = victim;
            fx_setEmitterPosition(emitter, victim, &out2);
            emitter->field_0x28 = 1;
            emitter->field_0x3a = 1;
            emitter->field_0x38 = 2;
            emitter->field_0x2a = 4;
            emitter->field_0x30 = 5;
            emitter->field_0x36 = 3;
            emitter->field_0x20 = 0x10000;
            diff2.x = victim->coords.x - attacker->coords.x;
            diff2.y = victim->coords.y - attacker->coords.y;
            emitter->field_0x37 = math_vector2_direction8(diff2);
            emitter->field_0x2e |= 0x6086;
            return FALSE;
        }

        {
            Player *player;
            u16 thorns;
            s32 critChance;
            bool crit;
            s32 damage;
            s32 hitSfx;

            if (PLAYER(playerIndex).inventory.slots.offhand.d.itemType == ITEM_TYPE_SHIELD &&
                combat_rollAvoidance(STAT_BLOCK_PERCENT, playerIndex))
            {
                return FALSE;
            }
            if (combat_rollAvoidance(STAT_RIPOSTE_PERCENT, playerIndex))
            {
                combat_resolvePvpAttack(victim, attacker);
            }

            player = &PLAYER(playerIndex);
            thorns = (u16)player->stats[STAT_THORNS_DAMAGE];
            if (player->stats[STAT_THORNS_DAMAGE] > 0)
            {
                s16 *attackerHp = &attacker->currentHp;
                *attackerHp -= thorns;
            }

            emitter = fx_allocEmitter(OBJ_PALETTE_GREEN, 0, 1);
            emitter->target = victim;
            fx_setEmitterPosition(emitter, victim, &out);
            emitter->field_0x36 = 0;
            emitter->field_0x37 = victim->facing;
            emitter->field_0x2e |= 0x6082;

            if (player->stats[STAT_CURSED] != 0)
            {
                critChance = PLAYER_STAT(attackerIndex, STAT_CRIT_CHANCE_PERCENT) << 1;
            }
            else
            {
                critChance = PLAYER_STAT(attackerIndex, STAT_CRIT_CHANCE_PERCENT);
            }
            // CHANGE START: Dwarven Rage forces critical damage, not just hit effects.
            if (PLAYER(attackerIndex).combatFlags.p &
                (PLAYER_COMBAT_FLAG_WARRIORS_POOL | PLAYER_COMBAT_FLAG_DWARVEN_RAGE))
            // CHANGE END
            {
                crit = TRUE;
            }
            else
            {
                crit = combat_rollPercentage((u16)critChance);
            }

            // return unused; called for its burst FX and sfx side effects
            combat_computePveDamage(attacker, victim, crit);

            if (crit ||
                (PLAYER(attackerIndex).combatFlags.p & PLAYER_COMBAT_FLAG_DWARVEN_RAGE) != 0)
            {
                emitter->field_0x3a = 0xc;
                emitter->field_0x38 = 3;
                emitter->field_0x30 = 0xf;
                hitSfx = SFX_COMBAT_CRIT_HIT;
            }
            else
            {
                emitter->field_0x3a = 4;
                emitter->field_0x38 = 1;
                emitter->field_0x30 = 5;
                hitSfx = (PLAYER(attackerIndex).combatFlags.p & PLAYER_COMBAT_FLAG_DAMAGE_TYPE)
                             ? SFX_COMBAT_HIT_SLASH
                             : SFX_COMBAT_HIT_IMPALE;
            }

            damage = combat_absorbDamageIntoShield(
                victim, (u16)combat_computePvpDamage(attacker, victim, crit), playerIndex);
            if (damage > 0)
            {
                if (damage < 0)
                {
                    damage = 5;
                }
                if (crit ||
                    (PLAYER(attackerIndex).combatFlags.p & PLAYER_COMBAT_FLAG_DWARVEN_RAGE) != 0)
                {
                    if (PLAYER(attackerIndex).heroId != HERO_ID_LEGOLAS)
                    {
                        actor_resetActionState(victim);
                        victim->actionState = ACTOR_STATE_KNOCKED_DOWN;
                        victim->field_0x64[0] |= 2;
                        {
                            u8 direction = (u8)actor_direction8Toward(attacker, victim);
                            Vector2Fp16 *velocity = &victim->velocity;
                            actor_setVelocityFromDirection8(velocity, victim->flags.p, direction,
                                                            victim->moveSpeed);
                        }
                    }
                    player_subtractHp(playerIndex, damage, FALSE);
                    hitSfx = SFX_COMBAT_KNOCKDOWN;
                }
                else
                {
                    player_subtractHp(playerIndex, damage, TRUE);
                }
                sfx_play(hitSfx);
            }
            return TRUE;
        }
    }
    else
    {
        sfx_play(SFX_COMBAT_EVADE);
        emitter = fx_allocEmitter(OBJ_PALETTE_WHITE, 0, 0);
        emitter->target = victim;
        fx_setEmitterPosition(emitter, victim, &out);
        emitter->field_0x28 = 1;
        emitter->field_0x3a = 1;
        emitter->field_0x38 = 2;
        emitter->field_0x2a = 4;
        emitter->field_0x30 = 5;
        emitter->field_0x36 = 3;
        emitter->field_0x20 = 0x10000;
        diff.x = victim->coords.x - attacker->coords.x;
        diff.y = victim->coords.y - attacker->coords.y;
        emitter->field_0x37 = math_vector2_direction8(diff);
        emitter->field_0x2e |= 0x6086;
        return FALSE;
    }
}
