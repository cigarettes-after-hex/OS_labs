#ifndef BEST_FIT_H
#define BEST_FIT_H

#include <stddef.h>

typedef struct BestFitAllocator BestFitAllocator;

BestFitAllocator *bf_createMemoryAllocator(void *realMemory, size_t memory_size);
void *bf_alloc(BestFitAllocator *allocator, size_t block_size);
void bf_free(BestFitAllocator *allocator, void *block);

#endif