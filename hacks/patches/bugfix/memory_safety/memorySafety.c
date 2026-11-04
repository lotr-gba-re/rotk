#include "memory.h"
#include "memory_helpers.h"

static void copyBackward(void *dest, const void *src, size_t n)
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

        // CHANGE START: Use aligned buffer bases after the tail counter reaches -1.
        sWords = src;
        dWords = dest;
        // CHANGE END

        wordCount = n / 4;
        for (j = wordCount - 1; j >= 0; j--)
        {
            dWords[j] = sWords[j];
        }
    }
}

/**
 * Copy n bytes from src to dest, copying backwards when dest lies inside [src, src + n].
 *
 * @return dest
 *
 * REPLACES (whole function): memory_memmove @0x08032aa8.
 */
void *memorySafety_memmove(void *dest, const void *src, size_t n)
{
    const u8 *s = src;
    u8 *d = dest;

    if (s + n < d || s > d)
    {
        memory_copyForward(dest, src, n);
        return dest;
    }
    else
    {
        // CHANGE: Call our fixed backward-copy helper
        copyBackward(dest, src, n);
        return dest;
    }
}

/**
 * Resize a block in place, splitting off or absorbing the following block as needed.
 *
 * @return ptr, or NULL when the block cannot grow in place
 *
 * REPLACES (whole function): memory_realloc @0x08032d04.
 */
void *memorySafety_realloc(void *ptr, size_t size)
{
    u8 *payload = ptr;
    HeapBlock *block = HEAP_BLOCK_OF(ptr);
    u32 heapIndex = block->link.heapIndex;
    u32 usable;

    size = HEAP_ALIGN_UP(size);
    usable = memory_heap_getUsableSize(block, heapIndex);

    // shrink: the surplus becomes a free block behind this one
    if (size < usable)
    {
        HeapBlock *tail = (HeapBlock *)(payload + size);

        memory_heap_linkBlock(block, tail);
        memory_heap_pushFreeBlock(tail, heapIndex);
        memory_heap_mergeNextBlock(tail, heapIndex);
    }
    // grow into next when it is free, any surplus staying free in its place
    else if (size > usable)
    {
        HeapBlock *next = block->next;
        u32 gain;
        u32 combined;

        // CHANGE START: A block at the heap end has no successor to grow into.
        if (next == NULL)
        {
            return NULL;
        }
        // CHANGE END
        // Absorbing next also reclaims its header.
        gain = memory_heap_getUsableSize(next, heapIndex) + sizeof(HeapBlock);
        combined = usable + gain;

        if (next->freePrev == HEAP_BLOCK_ALLOCATED || size > combined)
        {
            return NULL;
        }
        if (size < combined)
        {
            HeapBlock *tail = (HeapBlock *)(payload + size);

            memory_heap_linkBlock(next, tail);
            memory_heap_linkFreeBlock(next, tail);
        }
        memory_heap_unlinkFreeBlock(next, heapIndex);
        memory_heap_unlinkBlock(next, heapIndex);
    }
    return ptr;
}
