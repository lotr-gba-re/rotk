#pragma once

#include "memory.h"
#include "variables.h"

static inline void memory_copyForward(void *dest, const void *src, size_t n)
{
    const u8 *s = src;
    u8 *d = dest;
    u32 i;

    // byte by byte when either pointer is unaligned
    if (IS_UNALIGNED(d) || IS_UNALIGNED(s))
    {
        for (i = 0; i < n; i++)
        {
            d[i] = s[i];
        }
    }
    // whole words, then the sub-word tail
    else
    {
        {
            u32 wordCount = n / 4;
            u32 *dWords = (u32 *)d;
            const u32 *sWords = (const u32 *)s;

            for (i = 0; i < wordCount; i++)
            {
                dWords[i] = sWords[i];
            }
        }

        {
            s32 tailBytes = n & 3;

            i = n - tailBytes;
            while (tailBytes-- != 0)
            {
                d[i] = s[i];
                i++;
            }
        }
    }
}

static inline void memory_copyBackward(void *dest, const void *src, size_t n)
{
    const u8 *s = src;
    u8 *d = dest;

    // byte by byte when either pointer is unaligned
    if (IS_UNALIGNED(d) || IS_UNALIGNED(s))
    {
        s32 i;

        for (i = n - 1; i >= 0; i--)
        {
            d[i] = s[i];
        }
    }
    // the sub-word tail from the top, then whole words
    else
    {
        const u32 *sWords;
        u32 *dWords;
        u32 wordCount;
        s32 i;
        s32 j;
        s32 tailBytes;

        tailBytes = n & 3;
        i = n - 1;
        while (tailBytes-- != 0)
        {
            d[i] = s[i];
            i--;
        }

#ifdef BUGFIX // the words start at the buffer base
        sWords = src;
        dWords = dest;
#else
        // BUG: tailBytes has run down to -1, so both word pointers sit one byte low. The
        // ARM7TDMI rounds unaligned addresses down and rotates the loaded word, so every
        // word is read one word below its source, rotated right by 24 bits, and stored one
        // word below its target. The topmost target word is never written.
        sWords = (const u32 *)((const u8 *)src + tailBytes);
        dWords = (u32 *)((u8 *)dest + tailBytes);
#endif

        wordCount = n / 4;
        for (j = wordCount - 1; j >= 0; j--)
        {
            dWords[j] = sWords[j];
        }
    }
}

static inline void *memory_allocBlock(u32 size)
{
    u32 heapIndex;
    HeapBlock *block;
    u32 usable;

    size = HEAP_ALIGN_UP(size);

    for (heapIndex = 0; heapIndex < g_HeapCount; heapIndex++)
    {
        for (block = g_Heaps[heapIndex].freeList; block != NULL; block = block->link.freeNext)
        {
            usable = memory_heap_getUsableSize(block, heapIndex);
            if (usable >= size)
            {
                goto found;
            }
        }
        // no block in this heap had room, try the next one
        continue;

    found:
        // split off the surplus as a free block
        if (usable > size)
        {
            HeapBlock *tail = (HeapBlock *)(HEAP_PAYLOAD(block) + size);

            memory_heap_linkBlock(block, tail);
            memory_heap_linkFreeBlock(block, tail);
        }
        memory_heap_unlinkFreeBlock(block, heapIndex);
        block->link.heapIndex = heapIndex;
        block->freePrev = HEAP_BLOCK_ALLOCATED;
        return HEAP_PAYLOAD(block);
    }
    return NULL;
}
