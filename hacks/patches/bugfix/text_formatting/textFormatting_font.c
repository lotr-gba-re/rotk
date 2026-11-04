#include "font.h"
#include "font_helpers.h"
#include "gba_io.h"
#include "variables.h"

/**
 * Draw one line without overflowing the source buffer.
 *
 * REPLACES (whole function): font_drawLine @0x0801cf74.
 */
s32 textFormatting_drawLine(s32 charbaseTileIndex, s32 x, s32 y, s32 maxWidth, char **pstr,
                            s32 alignment, u16 *widthOut)
{
    char line[FONT_LINE_BUFFER_SIZE];
    FontDesc *fontDesc = g_FontRenderCtx.fontDesc;
    char *str = *pstr;
    char *lineEnd = NULL;
    char *hyphenEnd = NULL;
    char *dst;
    s32 width = 0;

    // Measure text and record wrap points until a newline or width overflow.
    for (; *str != '\0' && width <= maxWidth; str++)
    {
        if (*str == '\n')
        {
            lineEnd = str;
            break;
        }

        if (*str == '@')
        {
            // Measure the template argument, not the two-character placeholder.
            str++;
            width += font_getStringWidth(g_FontTemplateArgs[FONT_TEMPLATE_ARG_INDEX(*str)]);
        }
        else
        {
            if (*str == ' ')
            {
                lineEnd = str;
            }

            width += font_getGlyphWidth(fontDesc, *str);
            if (*str == '-' && width <= maxWidth)
            {
                hyphenEnd = str + 1;
            }
        }
    }

    // Use the whole string if it fits
    if (*str == '\0' && width <= maxWidth)
    {
        lineEnd = str;
    }

    if (lineEnd == NULL)
    {
        if (hyphenEnd == NULL)
        {
            // No fitting breakpoint, don't draw
            return charbaseTileIndex;
        }

        // Use a hyphen wrap point if no other wrap point exists
        lineEnd = hyphenEnd;
    }

    // CHANGE START (line buffer): Limit source bytes without splitting placeholders.
    {
        char *boundedEnd = *pstr;
        s32 remaining = FONT_LINE_BUFFER_SIZE - 1;

        while (boundedEnd < lineEnd && remaining > 0)
        {
            s32 bytes = *boundedEnd == '@' ? 2 : 1;

            if (bytes > remaining)
            {
                break;
            }
            boundedEnd += bytes;
            remaining -= bytes;
        }
        lineEnd = boundedEnd;
    }
    // CHANGE END

    // Copy until chosen line end
    dst = line;
    str = *pstr;
    *pstr = lineEnd;
    while (str != lineEnd)
    {
        *dst++ = *str++;
    }
    *dst = '\0';

    // Render the selected line and report its pixel width.
    charbaseTileIndex = font_drawString(charbaseTileIndex, x, y, line, alignment);
    *widthOut = font_getStringWidth(line);

    // Advance past the newline and spaces before the next line.
    if (**pstr == '\n')
    {
        (*pstr)++;
    }
    while (**pstr == ' ')
    {
        (*pstr)++;
    }

    return charbaseTileIndex;
}

/**
 * Rasterize text while allowing empty template arguments.
 *
 * REPLACES (whole function): font_rasterizeString @0x0801d210.
 */
s32 textFormatting_rasterizeString(s32 charbaseTileIndex, s32 x, s32 y, char *str)
{
    union {
        u32 words[64];
        u8 bytes[0x100];
    } tileColumn;
    char *resumeCursor;
    bool readingTemplateArg;
    u16 *screenEntry;
    u8 *charbase;
    s32 colorIndex;
    FontDesc *fontDesc;
    s32 tileRows;
    u32 *columnWords;
    s32 tileIndex = charbaseTileIndex;
    char *textCursor;

    // Prepare the first tile column and its background.
    screenEntry = font_screenEntryAt(g_FontRenderCtx.screenbase, x, y);
    charbase = g_FontRenderCtx.charbase;
    colorIndex = g_FontRenderCtx.colorIndex;
    fontDesc = g_FontRenderCtx.fontDesc;
    // Work in pixel offsets within the tile column.
    x &= TILE_WIDTH - 1;
    y &= TILE_HEIGHT - 1;
    tileRows = (y + fontDesc->height + TILE_HEIGHT - 1) >> 3;
    columnWords = tileColumn.words;
    font_prepareTileColumn(tileColumn.words, tileRows, screenEntry, charbase);

    textCursor = str;
    resumeCursor = textCursor;
    readingTemplateArg = FALSE;
    // Walk the text, expanding template arguments one level deep.
    while (*textCursor != '\0' || readingTemplateArg)
    {
        u8 *glyphCursor;
        s32 glyphBitShift;
        s32 glyphIndex;
        u32 glyphColumnsRemaining;

        // Resume after a template argument ends.
        if (readingTemplateArg && *textCursor == '\0')
        {
            textCursor = resumeCursor;
            readingTemplateArg = FALSE;
            if (*textCursor == '\0')
            {
                break;
            }
        }
        if (!readingTemplateArg && *textCursor == '@')
        {
            textCursor++;
            resumeCursor = textCursor;
            textCursor = g_FontTemplateArgs[FONT_TEMPLATE_ARG_INDEX(*textCursor)];
            resumeCursor++;
            readingTemplateArg = TRUE;
            // CHANGE START (empty argument): Resume without drawing its terminator.
            if (*textCursor == '\0')
            {
                continue;
            }
            // CHANGE END
        }

        glyphIndex = font_getGlyphIndex(fontDesc, *textCursor);
        // Glyph data is a continuous stream of column-major 2bpp samples.
        glyphCursor = fontDesc->glyphBitmaps + fontDesc->glyphOffsets[glyphIndex];
        glyphBitShift = 0;
        glyphColumnsRemaining = fontDesc->glyphWidths[glyphIndex];
        while (glyphColumnsRemaining--)
        {
            u32 glyphRowsRemaining;
            s32 sample;
            u8 *pixelDestination;

            // Rasterize one glyph column in the target pixel format.
            if (g_FontRenderCtx.colors256 == TRUE)
            {
                pixelDestination = tileColumn.bytes + y * TILE_WIDTH + x;
                glyphRowsRemaining = fontDesc->height;
                while (glyphRowsRemaining--)
                {
                    if (glyphBitShift == 8)
                    {
                        glyphBitShift = 0;
                        glyphCursor++;
                    }
                    sample = font_readGlyphSample(glyphCursor, glyphBitShift);
                    if (sample != 0)
                    {
                        *pixelDestination = sample + colorIndex;
                    }
                    pixelDestination += TILE_WIDTH;
                    glyphBitShift += 2;
                }
            }
            else
            {
                pixelDestination = tileColumn.bytes + (y * TILE_WIDTH + x) / 2;
                glyphRowsRemaining = fontDesc->height;
                while (glyphRowsRemaining--)
                {
                    if (glyphBitShift == 8)
                    {
                        glyphBitShift = 0;
                        glyphCursor++;
                    }
                    sample = font_readGlyphSample(glyphCursor, glyphBitShift);
                    if (sample != 0)
                    {
                        font_write4bppPixel(pixelDestination, x, sample, colorIndex);
                    }
                    pixelDestination += TILE_WIDTH / 2;
                    glyphBitShift += 2;
                }
            }
            // Flush each completed 8-pixel-wide tile column.
            x++;
            if (x == TILE_WIDTH)
            {
                x = 0;
                font_writeCellColumn(columnWords, tileRows, screenEntry, charbase, tileIndex);
                tileIndex += tileRows;
                screenEntry++;
                font_prepareTileColumn(columnWords, tileRows, screenEntry, charbase);
            }
        }
        textCursor++;
    }

    // Flush a trailing partial tile column.
    if (x > 0)
    {
        font_writeCellColumn(columnWords, tileRows, screenEntry, charbase, tileIndex);
        tileIndex += tileRows;
    }
    g_FontRenderCtx.dirty = TRUE;
    return tileIndex;
}
