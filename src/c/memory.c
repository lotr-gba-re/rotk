#include "memory.h"
#include "gba_io.h"
#include "memory_helpers.h"
#include "variables.h"

static void mergeIntoPrevBlock(HeapBlock *block, u32 heapIndex);

/**
 * Copy n bytes from src to dest, copying backwards when dest lies inside [src, src + n].
 *
 * BUG: the backward path corrupts the copy whenever both pointers are word aligned; only
 * the unaligned byte path copies correctly.
 *
 * @return dest
 *
 * @romaddress 0x08032aa8
 */
void *memory_memmove(void *dest, const void *src, size_t n)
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
        memory_copyBackward(dest, src, n);
        return dest;
    }
}

/**
 * Register the single game heap over the EWRAM tail.
 *
 * @romaddress 0x08032ba0
 */
void memory_init(void)
{
    memory_addHeap(0, g_HeapArena, EWRAM_BASE + EWRAM_SIZE);
}

/**
 * Allocate size bytes from the game heap, uninitialized.
 *
 * @return the block, or NULL when no heap has room
 *
 * @romaddress 0x08032bb8
 */
void *memory_malloc(size_t size)
{
    return memory_allocBlock(size);
}

/**
 * memory_malloc plus a zero fill.
 *
 * @romaddress 0x08032c38
 */
void *memory_zalloc(size_t size)
{
    void *ptr;

    // Rounded here as well so the fill covers the whole block.
    size = HEAP_ALIGN_UP(size);
    ptr = memory_allocBlock(size);
    if (ptr != NULL)
    {
        memory_memset(ptr, 0, size);
    }
    return ptr;
}

/**
 * Free a block returned by memory_malloc or memory_zalloc.
 *
 * @romaddress 0x08032cdc
 */
void memory_free(void *ptr)
{
    HeapBlock *block = HEAP_BLOCK_OF(ptr);
    u32 heapIndex = block->link.heapIndex;

    memory_heap_pushFreeBlock(block, heapIndex);
    memory_heap_mergeNextBlock(block, heapIndex);
    mergeIntoPrevBlock(block, heapIndex);
}

/**
 * Resize a block in place, splitting off or absorbing the following block as needed.
 *
 * @return ptr, or NULL when the block cannot grow in place
 *
 * @romaddress 0x08032d04
 */
void *memory_realloc(void *ptr, size_t size)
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
        // BUG: The topmost block ends at the heap boundary and cannot grow in place.
        // Its NULL successor is dereferenced instead of returning failure with the block intact.
        HeapBlock *next = block->next;
        u32 gain;
        u32 combined;

#ifdef BUGFIX
        if (next == NULL)
        {
            return NULL;
        }
#endif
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

/**
 * Fill the first count bytes of dest with the low byte of value.
 *
 * @return dest
 *
 * @romaddress 0x08032d9c
 */
void *memory_memset(void *dest, u32 value, size_t count)
{
    u8 *d = dest;
    u32 i;
    u32 headBytes = 4 - WORD_OFFSET(d);
    u32 wordCount;
    u32 fill;
    u32 *dWords;
    u32 tailBytes;

    // Bytes up to the next word boundary, then whole words, then the sub-word tail.
    if (headBytes != 4)
    {
        if (count < headBytes)
        {
            headBytes = count;
        }
        for (i = 0; i < headBytes; i++)
        {
            d[i] = value;
        }
        count -= i;
        d += i;
    }

    wordCount = count / 4;
    fill = (value << 8) | value;
    fill |= fill << 16;
    dWords = (u32 *)d;
    for (i = 0; i < wordCount; i++)
    {
        dWords[i] = fill;
    }
    d += i * 4;

    tailBytes = count & 3;
    for (i = 0; i < tailBytes; i++)
    {
        d[i] = value;
    }

    return dest;
}

/**
 * Copy n bytes from src to dest. Undefined for overlapping buffers, use memory_memmove.
 *
 * @return dest
 *
 * @romaddress 0x08032e08
 */
void *memory_memcpy(void *dest, const void *src, size_t n)
{
    memory_copyForward(dest, src, n);
    return dest;
}

/**
 * Always returns TRUE.
 *
 * @romaddress 0x08032e70
 */
bool memory_stubReturnTrue(void)
{
    return TRUE;
}

/**
 * Register [base, end) as heap heapIndex: one free block over the region past a leading
 * HEAP_ALIGN gap.
 *
 * @romaddress 0x08032e74
 */
void memory_addHeap(u32 heapIndex, void *base, void *end)
{
    u8 *first = base;
    u8 *last = end;
    HeapBlock *firstBlock = (HeapBlock *)(first + HEAP_ALIGN);
    u32 size = last - first - HEAP_ALIGN;
    HeapBlock *block;

    g_Heaps[heapIndex].firstBlock = firstBlock;
    g_Heaps[heapIndex].freeList = firstBlock;
    g_Heaps[heapIndex].size = size;
    g_Heaps[heapIndex].end = end;

    block = g_Heaps[heapIndex].firstBlock;
    block->next = NULL;
    block->prev = NULL;
    block->link.freeNext = NULL;
    block->freePrev = NULL;

    g_HeapCount++;
}

/**
 * Payload bytes of a block: the gap up to the next block or the end of the heap.
 *
 * @romaddress 0x08032ebc
 */
u32 memory_heap_getUsableSize(HeapBlock *block, u32 heapIndex)
{
    u8 *end = (u8 *)block->next;

    if (end == NULL)
    {
        end = g_Heaps[heapIndex].end;
    }

    return end - (u8 *)block - sizeof(HeapBlock);
}

/**
 * Insert newBlock behind block in the address-ordered list.
 *
 * @romaddress 0x08032edc
 */
void memory_heap_linkBlock(HeapBlock *block, HeapBlock *newBlock)
{
    HeapBlock *next;

    newBlock->prev = block;
    next = block->next;
    newBlock->next = next;
    block->next = newBlock;
    if (next != NULL)
    {
        next->prev = newBlock;
    }
}

/**
 * Insert newBlock behind block in the free list.
 *
 * @romaddress 0x08032ef0
 */
void memory_heap_linkFreeBlock(HeapBlock *block, HeapBlock *newBlock)
{
    HeapBlock *freeNext;

    newBlock->freePrev = block;
    freeNext = block->link.freeNext;
    newBlock->link.freeNext = freeNext;
    block->link.freeNext = newBlock;
    if (freeNext != NULL)
    {
        freeNext->freePrev = newBlock;
    }
}

/**
 * Push block onto the head of the heap's free list.
 *
 * @romaddress 0x08032f04
 */
void memory_heap_pushFreeBlock(HeapBlock *block, u32 heapIndex)
{
    HeapBlock *head;

    block->freePrev = NULL;
    head = g_Heaps[heapIndex].freeList;
    block->link.freeNext = head;
    g_Heaps[heapIndex].freeList = block;
    if (head != NULL)
    {
        head->freePrev = block;
    }
}

/**
 * Remove block from the address-ordered list.
 *
 * @romaddress 0x08032f28
 */
void memory_heap_unlinkBlock(HeapBlock *block, u32 heapIndex)
{
    if (block->prev != NULL)
    {
        block->prev->next = block->next;
    }
    else
    {
        g_Heaps[heapIndex].firstBlock = block->next;
    }

    if (block->next != NULL)
    {
        block->next->prev = block->prev;
    }
}

/**
 * Remove block from the free list.
 *
 * @romaddress 0x08032f54
 */
void memory_heap_unlinkFreeBlock(HeapBlock *block, u32 heapIndex)
{
    if (block->freePrev != NULL)
    {
        block->freePrev->link.freeNext = block->link.freeNext;
    }
    else
    {
        g_Heaps[heapIndex].freeList = block->link.freeNext;
    }

    if (block->link.freeNext != NULL)
    {
        block->link.freeNext->freePrev = block->freePrev;
    }
}

/**
 * Fold block into the preceding block when that one is free.
 *
 * Expects block to head the heap's free list.
 *
 * @romaddress 0x08032f84
 */
static void mergeIntoPrevBlock(HeapBlock *block, u32 heapIndex)
{
    HeapBlock *prev = block->prev;

    if (prev != NULL && prev->freePrev != HEAP_BLOCK_ALLOCATED)
    {
        HeapBlock *head = g_Heaps[heapIndex].freeList;
        HeapBlock *freeNext = block->link.freeNext;

        if (head == block)
        {
            g_Heaps[heapIndex].freeList = freeNext;
        }
        // prev is free, so it sits on the list behind block and freeNext is non-NULL.
        freeNext->freePrev = NULL;

        prev->next = block->next;
        if (block->next != NULL)
        {
            block->next->prev = prev;
        }
    }
}

/**
 * Fold the following block into block when that one is free.
 *
 * Expects block to head the heap's free list, so the absorbed block is never the head.
 *
 * @romaddress 0x08032fc8
 */
void memory_heap_mergeNextBlock(HeapBlock *block, u32 heapIndex __attribute__((unused)))
{
    HeapBlock *next = block->next;

    if (next != NULL && next->freePrev != HEAP_BLOCK_ALLOCATED)
    {
        if (next->freePrev != NULL)
        {
            next->freePrev->link.freeNext = next->link.freeNext;
        }
        if (next->link.freeNext != NULL)
        {
            next->link.freeNext->freePrev = next->freePrev;
        }

        block->next = next->next;
        if (next->next != NULL)
        {
            next->next->prev = block;
        }
    }
}
