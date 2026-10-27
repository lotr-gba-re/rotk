#pragma once

#include "font.h"
#include "variables.h"

static inline s32 font_readGlyphSample(const u8 *glyphCursor, s32 glyphBitShift)
{
    return (*glyphCursor >> glyphBitShift) & 3;
}

static inline void font_write4bppPixel(u8 *pixelDestination, s32 x, s32 sample, s32 colorIndex)
{
    if ((x & 1) == 0)
    {
        *pixelDestination = (*pixelDestination & 0xf0) | (sample + colorIndex);
    }
    else
    {
        *pixelDestination = (*pixelDestination & 0xf) | ((sample + colorIndex) << 4);
    }
}

static inline s32 font_getGlyphIndex(const FontDesc *fontDesc, u8 character)
{
    s32 index = character - fontDesc->firstChar;

    if (index < 0 || index > fontDesc->lastChar - fontDesc->firstChar)
    {
        index = 1;
    }
    return index;
}

static inline void font_prepareTileColumn(u32 *tiles, s32 tileRows, u16 *screenEntry, u8 *charbase)
{
    if (g_FontRenderCtx.backgroundColor == -1)
    {
        font_readCellColumn(tiles, tileRows, screenEntry, charbase);
    }
    else
    {
        font_fillTiles(tiles, tileRows, g_FontRenderCtx.backgroundColor);
    }
}

static inline u32 font_getStringWidthInline(char *str)
{
    FontDesc *fontDesc = g_FontRenderCtx.fontDesc;
    s32 width = 0;

    for (; *str != '\0'; str++)
    {
        if (*str == '@')
        {
            str++;
            width += font_getStringWidth(g_FontTemplateArgs[FONT_TEMPLATE_ARG_INDEX(*str)]);
        }
        else
        {
            width += font_getGlyphWidth(fontDesc, *str);
        }
    }
    return width;
}

static inline u32 font_getStringHeightInline(char *str)
{
    u32 height = 0;

    if (*str != '\0')
    {
        height = g_FontRenderCtx.fontDesc->height;
    }
    return height;
}

static inline void font_setTemplateArgInline(char *src, s32 argIndex)
{
    char *dst = g_FontTemplateArgs[argIndex];

    while (*src != '\0')
    {
        *dst++ = *src++;
    }
    *dst = '\0';
}

static inline void font_setIntTemplateArgInline(s32 value, s32 argIndex)
{
    text_formatInt(value, g_FontTemplateArgs[argIndex]);
}
