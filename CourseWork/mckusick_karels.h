#ifndef MCKUSICK_KARELS_H
#define MCKUSICK_KARELS_H

#include <stddef.h>

typedef struct MKAllocator MKAllocator;

MKAllocator *mk_createMemoryAllocator(void *realMemory, size_t memory_size);
void *mk_alloc(MKAllocator *allocator, size_t block_size);
void mk_free(MKAllocator *allocator, void *block);

#endif