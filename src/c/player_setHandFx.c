#include "fx.h"
#include "player.h"
#include "sprite.h"
#include "variables.h"

/**
 * Replace a held item's particles and flicker, including intrinsic unique-item effects.
 *
 * @param hand 0 for the main hand, 1 for the offhand
 *
 * @romaddress 0x08026b28
 */
void player_setHandFx(u32 playerIndex, u32 hand, Item item)
{
    Actor *owner = PLAYER(playerIndex).ownerActor;
    u32 particlePalette = 0;
    u32 animation = -1;
    u32 prefixFlags = 0;
    u32 suffixFlags = 0;
    bool32 flicker = FALSE;
    FxEmitter *emitter;

    // Reset the hand's previous effects.
    sprite_clearSlotFlicker(owner, hand);
    if (hand == 0)
    {
        if (PLAYER(playerIndex).handFxEmitters[0] != NULL)
        {
            fx_freeEmitter(PLAYER(playerIndex).handFxEmitters[0]);
            PLAYER(playerIndex).handFxEmitters[0] = NULL;
        }
    }
    else
    {
        if (PLAYER(playerIndex).handFxEmitters[1] != NULL)
        {
            fx_freeEmitter(PLAYER(playerIndex).handFxEmitters[1]);
            PLAYER(playerIndex).handFxEmitters[1] = NULL;
        }
    }

    if (ITEM_HAS_PREFIX(item) && ITEM_TYPE_INFO(item).prefixFlags != NULL)
    {
        prefixFlags = ITEM_TYPE_INFO(item).prefixFlags[item.d.prefixIndex].p;
    }
    else if (item.d.itemType == ITEM_TYPE_UNIQUE)
    {
        // Unique items store intrinsic appearance flags by base index.
        prefixFlags = ITEM_TYPE_INFO(item).prefixFlags[item.d.baseIndex].p;
    }

    if (ITEM_HAS_SUFFIX(item))
    {
        suffixFlags = ItemSuffixFlags[item.d.suffixIndex].p;
    }
    if (suffixFlags != 0)
    {
        if (suffixFlags & AFFIX_FLAG_FLICKER)
        {
            flicker = TRUE;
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

    // A suffix particle animation suppresses the prefix's particles and flicker.
    if (animation == 0xffffffff)
    {
        if (prefixFlags != 0)
        {
            if (prefixFlags & AFFIX_FLAG_FLICKER)
            {
                flicker = TRUE;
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
        emitter = fx_allocEmitter(particlePalette, 0, (u8)animation);
        if (emitter != NULL)
        {
            emitter->target = owner;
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
            emitter->field_0x3f = hand;
            if (hand == 0)
            {
                PLAYER(playerIndex).handFxEmitters[0] = emitter;
            }
            else
            {
                PLAYER(playerIndex).handFxEmitters[1] = emitter;
            }
        }
    }
    if (flicker)
    {
        sprite_setSlotFlicker(owner, hand);
    }
}
