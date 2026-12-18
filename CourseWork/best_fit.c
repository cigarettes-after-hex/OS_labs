#include "best_fit.h"
#include <stdint.h>

#define ALIGNMENT _Alignof(max_align_t)
#define ALIGN_UP(n) (((n) + ALIGNMENT - 1) / ALIGNMENT * ALIGNMENT)

typedef struct FreeBlock {
    size_t size;
    struct FreeBlock *next;
} FreeBlock;

struct BestFitAllocator {
    FreeBlock *head;
};

#define HEADER_SIZE ALIGN_UP(sizeof(FreeBlock))

BestFitAllocator *bf_createMemoryAllocator(void *realMemory, size_t memory_size)
{
    size_t offset = ALIGN_UP(sizeof(BestFitAllocator));
    if (!realMemory || (uintptr_t)realMemory % ALIGNMENT != 0 ||
        memory_size < offset + HEADER_SIZE + ALIGNMENT)
        return NULL;

    BestFitAllocator *allocator = realMemory;
    FreeBlock *first = (FreeBlock *)((char *)realMemory + offset);
    first->size = (memory_size - offset - HEADER_SIZE) / ALIGNMENT * ALIGNMENT;
    first->next = NULL;
    allocator->head = first;
    return allocator;
}

void *bf_alloc(BestFitAllocator *allocator, size_t block_size)
{
    if (!allocator || block_size == 0 || block_size > SIZE_MAX - (ALIGNMENT - 1))
        return NULL;
    size_t size = ALIGN_UP(block_size);
    FreeBlock *best = NULL, *best_prev = NULL, *prev = NULL;

    for (FreeBlock *cur = allocator->head; cur; cur = cur->next) {
        if (cur->size >= size && (!best || cur->size < best->size)) {
            best = cur;
            best_prev = prev;
            if (best->size == size)
                break;
        }
        prev = cur;
    }
    if (!best)
        return NULL;

    FreeBlock *next = best->next;
    if (best->size - size >= HEADER_SIZE + ALIGNMENT) {
        FreeBlock *rest = (FreeBlock *)((char *)best + HEADER_SIZE + size);
        rest->size = best->size - size - HEADER_SIZE;
        rest->next = next;
        next = rest;
        best->size = size;
    }
    if (best_prev)
        best_prev->next = next;
    else
        allocator->head = next;

    return (char *)best + HEADER_SIZE;
}

void bf_free(BestFitAllocator *allocator, void *block)
{
    if (!allocator || !block)
        return;

    FreeBlock *released = (FreeBlock *)((char *)block - HEADER_SIZE);
    FreeBlock *prev = NULL, *next = allocator->head;

    while (next && (uintptr_t)next < (uintptr_t)released) {
        prev = next;
        next = next->next;
    }
    released->next = next;
    if (prev)
        prev->next = released;
    else
        allocator->head = released;

    if (next && (char *)released + HEADER_SIZE + released->size == (char *)next) {
        released->size += HEADER_SIZE + next->size;
        released->next = next->next;
    }
    if (prev && (char *)prev + HEADER_SIZE + prev->size == (char *)released) {
        prev->size += HEADER_SIZE + released->size;
        prev->next = released->next;
    }
}