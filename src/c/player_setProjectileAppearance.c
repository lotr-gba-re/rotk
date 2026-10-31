#include "fx.h"
#include "player.h"
#include "variables.h"

/**
 * Set a fired projectile's palette and particles from its bow and equipped arrows.
 *
 * @romaddress 0x08026e88
 */
void player_setProjectileAppearance(s32 playerIndex, Actor *projectile, Item bow)
{
    Actor *owner = PLAYER(playerIndex).ownerActor;
    u32 spritePalette = -1;
    u32 particlePalette = -1;
    u32 animation = -1;
    u32 prefixFlags = 0;
    u32 suffixFlags = 0;
    bool32 flicker = FALSE;
    FxEmitter *emitter;

    if (projectile->as.projectile.arrowIndex != -1)
    {
        prefixFlags = ArrowAffixFlags[projectile->as.projectile.arrowIndex].p;
    }
    else if (ITEM_HAS_PREFIX(bow) && ITEM_TYPE_INFO(bow).prefixFlags != NULL)
    {
        prefixFlags = ITEM_TYPE_INFO(bow).prefixFlags[bow.d.prefixIndex].p;
    }
    // BUG: Intrinsic unique bow projectile appearance flags are not checked
    //      anywhere and are thus not applied.
#ifdef BUGFIX
    else if (bow.d.itemType == ITEM_TYPE_UNIQUE)
    {
        // Roll unique item appearance flags into prefix handling as uniques cannot
        // have prefixes anyway.
        prefixFlags = ITEM_TYPE_INFO(bow).prefixFlags[bow.d.baseIndex].p;
    }
#endif

    if (ITEM_HAS_SUFFIX(bow))
    {
        suffixFlags = ItemSuffixFlags[bow.d.suffixIndex].p;
    }
    if (suffixFlags != 0)
    {
        if (suffixFlags & AFFIX_FLAG_FLICKER)
        {
            flicker = TRUE;
        }

        // palette handling
        if (suffixFlags &
            (AFFIX_FLAG_PALETTE_WHITE | AFFIX_FLAG_PALETTE_RED | AFFIX_FLAG_PALETTE_GREEN |
             AFFIX_FLAG_PALETTE_BLUE | AFFIX_FLAG_PALETTE_BROWN | AFFIX_FLAG_PALETTE_DARK |
             AFFIX_FLAG_PALETTE_GOLD))
        {
            if (suffixFlags & AFFIX_FLAG_PALETTE_WHITE)
            {
                spritePalette = OBJ_PALETTE_WHITE;
            }
            else if (suffixFlags & AFFIX_FLAG_PALETTE_RED)
            {
                spritePalette = OBJ_PALETTE_RED;
            }
            else if (suffixFlags & AFFIX_FLAG_PALETTE_GREEN)
            {
                spritePalette = OBJ_PALETTE_GREEN;
            }
            else if (suffixFlags & AFFIX_FLAG_PALETTE_BLUE)
            {
                spritePalette = OBJ_PALETTE_BLUE;
            }
            else if (suffixFlags & AFFIX_FLAG_PALETTE_BROWN)
            {
                spritePalette = OBJ_PALETTE_BROWN;
            }
            else if (suffixFlags & AFFIX_FLAG_PALETTE_DARK)
            {
                spritePalette = OBJ_PALETTE_DARK;
            }
            else if (suffixFlags & AFFIX_FLAG_PALETTE_GOLD)
            {
                spritePalette = OBJ_PALETTE_GOLD;
            }
        }

        // particle handling
        if (suffixFlags & (AFFIX_FLAG_PARTICLE_SPARKLES | AFFIX_FLAG_PARTICLE_RISING_STREAK |
                           AFFIX_FLAG_PARTICLE_GLOW_MOTE))
        {
            if (suffixFlags & AFFIX_FLAG_PARTICLE_SPARKLES)
            {
                animation = FX_PARTICLE_ANIMATION_SPARKLES;
            }
            else if (suffixFlags & AFFIX_FLAG_PARTICLE_RISING_STREAK)
            {
                animation = FX_PARTICLE_ANIMATION_RISING_STREAK;
            }
            else if (suffixFlags & AFFIX_FLAG_PARTICLE_GLOW_MOTE)
            {
                animation = FX_PARTICLE_ANIMATION_GLOW_MOTE;
            }
            if (animation != 0xffffffff)
            {
                if (suffixFlags & AFFIX_FLAG_PARTICLE_WHITE)
                {
                    particlePalette = OBJ_PALETTE_WHITE;
                }
                else if (suffixFlags & AFFIX_FLAG_PARTICLE_RED)
                {
                    particlePalette = OBJ_PALETTE_RED;
                }
                else if (suffixFlags & AFFIX_FLAG_PARTICLE_GREEN)
                {
                    particlePalette = OBJ_PALETTE_GREEN;
                }
                else if (suffixFlags & AFFIX_FLAG_PARTICLE_BLUE)
                {
                    particlePalette = OBJ_PALETTE_BLUE;
                }
                else if (suffixFlags & AFFIX_FLAG_PARTICLE_BROWN)
                {
                    particlePalette = OBJ_PALETTE_BROWN;
                }
                else if (suffixFlags & AFFIX_FLAG_PARTICLE_DARK)
                {
                    particlePalette = OBJ_PALETTE_DARK;
                }
                else if (suffixFlags & AFFIX_FLAG_PARTICLE_GOLD)
                {
                    particlePalette = OBJ_PALETTE_GOLD;
                }
                else
                {
                    particlePalette = OBJ_PALETTE_WHITE;
                }
            }
        }
    }

    if (animation == 0xffffffff)
    {
        if (prefixFlags != 0)
        {
            if (prefixFlags & AFFIX_FLAG_FLICKER)
            {
                flicker = TRUE;
            }

            // palette handling
            if (prefixFlags &
                (AFFIX_FLAG_PALETTE_WHITE | AFFIX_FLAG_PALETTE_RED | AFFIX_FLAG_PALETTE_GREEN |
                 AFFIX_FLAG_PALETTE_BLUE | AFFIX_FLAG_PALETTE_BROWN | AFFIX_FLAG_PALETTE_DARK |
                 AFFIX_FLAG_PALETTE_GOLD))
            {
                if (prefixFlags & AFFIX_FLAG_PALETTE_WHITE)
                {
                    spritePalette = OBJ_PALETTE_WHITE;
                }
                else if (prefixFlags & AFFIX_FLAG_PALETTE_RED)
                {
                    spritePalette = OBJ_PALETTE_RED;
                }
                else if (prefixFlags & AFFIX_FLAG_PALETTE_GREEN)
                {
                    spritePalette = OBJ_PALETTE_GREEN;
                }
                else if (prefixFlags & AFFIX_FLAG_PALETTE_BLUE)
                {
                    spritePalette = OBJ_PALETTE_BLUE;
                }
                else if (prefixFlags & AFFIX_FLAG_PALETTE_BROWN)
                {
                    spritePalette = OBJ_PALETTE_BROWN;
                }
                else if (prefixFlags & AFFIX_FLAG_PALETTE_DARK)
                {
                    spritePalette = OBJ_PALETTE_DARK;
                }
                else if (prefixFlags & AFFIX_FLAG_PALETTE_GOLD)
                {
                    spritePalette = OBJ_PALETTE_GOLD;
                }
            }

            // particle handling
            if (prefixFlags & (AFFIX_FLAG_PARTICLE_SPARKLES | AFFIX_FLAG_PARTICLE_RISING_STREAK |
                               AFFIX_FLAG_PARTICLE_GLOW_MOTE))
            {
                if (prefixFlags & AFFIX_FLAG_PARTICLE_SPARKLES)
                {
                    animation = FX_PARTICLE_ANIMATION_SPARKLES;
                }
                else if (prefixFlags & AFFIX_FLAG_PARTICLE_RISING_STREAK)
                {
                    animation = FX_PARTICLE_ANIMATION_RISING_STREAK;
                }
                else if (prefixFlags & AFFIX_FLAG_PARTICLE_GLOW_MOTE)
                {
                    animation = FX_PARTICLE_ANIMATION_GLOW_MOTE;
                }
                if (animation != 0xffffffff)
                {
                    if (prefixFlags & AFFIX_FLAG_PARTICLE_WHITE)
                    {
                        particlePalette = OBJ_PALETTE_WHITE;
                    }
                    else if (prefixFlags & AFFIX_FLAG_PARTICLE_RED)
                    {
                        particlePalette = OBJ_PALETTE_RED;
                    }
                    else if (prefixFlags & AFFIX_FLAG_PARTICLE_GREEN)
                    {
                        particlePalette = OBJ_PALETTE_GREEN;
                    }
                    else if (prefixFlags & AFFIX_FLAG_PARTICLE_BLUE)
                    {
                        particlePalette = OBJ_PALETTE_BLUE;
                    }
                    else if (prefixFlags & AFFIX_FLAG_PARTICLE_BROWN)
                    {
                        particlePalette = OBJ_PALETTE_BROWN;
                    }
                    else if (prefixFlags & AFFIX_FLAG_PARTICLE_DARK)
                    {
                        particlePalette = OBJ_PALETTE_DARK;
                    }
                    else if (prefixFlags & AFFIX_FLAG_PARTICLE_GOLD)
                    {
                        particlePalette = OBJ_PALETTE_GOLD;
                    }
                    else
                    {
                        particlePalette = OBJ_PALETTE_WHITE;
                    }
                }
            }
        }
    }

    if (animation != 0xffffffff)
    {
        u16 emitterAnimation = animation;
        emitter = fx_allocEmitter(particlePalette, 0, (u8)emitterAnimation);
        if (emitter != NULL)
        {
            emitter->target = projectile;
            emitter->field_0x3a = 0;
            emitter->field_0x38 = 1;
            if (animation == FX_PARTICLE_ANIMATION_SPARKLES)
            {
                emitter->field_0x2a = 12;
                emitter->field_0x28 = 6;
            }
            else
            {
                emitter->field_0x2a = 5;
                emitter->field_0x28 = 2;
            }
            emitter->field_0x30 = 2;
            emitter->field_0x36 = 4;
            emitter->field_0x37 = owner->facing;
            emitter->field_0x2e |= 0x180;
            emitter->field_0x3c[1] = 30;
            emitter->field_0x3c[0] = 5;
            emitter->field_0x3f = 0xff;
        }
    }
    if (spritePalette != 0xffffffff)
    {
        projectile->oam.paletteNumber = spritePalette;
    }
    if (flicker)
    {
        projectile->spriteFlags |= ACTOR_SPRITE_FLAG_FLICKER;
    }
}
