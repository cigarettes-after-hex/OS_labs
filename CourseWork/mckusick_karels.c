#include "mckusick_karels.h"
#include <limits.h>
#include <stdint.h>
#include <unistd.h>

#define MAX_CLASSES (sizeof(size_t) * CHAR_BIT)
#define PAGE_FREE 0
#define PAGE_LARGE (-1)
#define PAGE_CONTINUATION (-2)

typedef struct FreeBlock {
    struct FreeBlock *next;
} FreeBlock;

typedef struct {
    int kind;
    size_t page_count;
} PageInfo;

struct MKAllocator {
    size_t page_size;
    size_t page_count;
    size_t min_size;
    char *memory;
    PageInfo *pages;
    FreeBlock *lists[MAX_CLASSES];
};

static int is_power_of_two(size_t value)
{
    while (value > 1) {
        if (value % 2 != 0)
            return 0;
        value /= 2;
    }
    return value == 1;
}

static size_t pages_for_size(size_t size, size_t page_size)
{
    size_t count = size / page_size;
    if (size % page_size != 0)
        count++;
    return count;
}

MKAllocator *mk_createMemoryAllocator(void *realMemory, size_t memory_size)
{
    long system_page = sysconf(_SC_PAGESIZE);
    if (system_page <= 0 || !realMemory)
        return NULL;
    size_t page_size = (size_t)system_page;
    size_t min_size = _Alignof(max_align_t);
    while (min_size < sizeof(FreeBlock))
        min_size *= 2;

    if (!is_power_of_two(page_size) || page_size < min_size || page_size > SIZE_MAX / 2)
        return NULL;
    if ((uintptr_t)realMemory % page_size != 0 || memory_size < sizeof(MKAllocator))
        return NULL;

    size_t total_pages = memory_size / page_size;
    if (total_pages > (memory_size - sizeof(MKAllocator)) / sizeof(PageInfo))
        return NULL;
    size_t metadata = sizeof(MKAllocator) + total_pages * sizeof(PageInfo);
    size_t metadata_pages = pages_for_size(metadata, page_size);
    if (metadata_pages >= total_pages)
        return NULL;

    MKAllocator *allocator = realMemory;
    allocator->page_size = page_size;
    allocator->min_size = min_size;
    allocator->page_count = total_pages - metadata_pages;
    allocator->pages = (PageInfo *)(allocator + 1);
    allocator->memory = (char *)realMemory + metadata_pages * page_size;
    for (size_t i = 0; i < MAX_CLASSES; i++)
        allocator->lists[i] = NULL;
    for (size_t i = 0; i < allocator->page_count; i++) {
        allocator->pages[i].kind = PAGE_FREE;
        allocator->pages[i].page_count = 0;
    }
    return allocator;
}

static size_t find_pages(MKAllocator *allocator, size_t count)
{
    size_t free_count = 0;
    for (size_t i = 0; i < allocator->page_count; i++) {
        if (allocator->pages[i].kind == PAGE_FREE) {
            free_count++;
            if (free_count == count)
                return i + 1 - count;
        } else {
            free_count = 0;
        }
    }
    return allocator->page_count;
}

static void *allocate_large(MKAllocator *allocator, size_t block_size)
{
    size_t count = pages_for_size(block_size, allocator->page_size);
    if (count > allocator->page_count)
        return NULL;
    size_t start = find_pages(allocator, count);
    if (start == allocator->page_count)
        return NULL;
    allocator->pages[start].kind = PAGE_LARGE;
    allocator->pages[start].page_count = count;
    for (size_t i = 1; i < count; i++)
        allocator->pages[start + i].kind = PAGE_CONTINUATION;
    return allocator->memory + start * allocator->page_size;
}

static int fill_class(MKAllocator *allocator, size_t index, size_t class_size)
{
    size_t count = pages_for_size(class_size, allocator->page_size);
    size_t start = find_pages(allocator, count);
    if (start == allocator->page_count)
        return 0;

    for (size_t i = 0; i < count; i++)
        allocator->pages[start + i].kind = (int)index + 1;

    char *base = allocator->memory + start * allocator->page_size;
    size_t area_size = count * allocator->page_size;
    for (size_t offset = 0; offset < area_size; offset += class_size) {
        FreeBlock *block = (FreeBlock *)(base + offset);
        block->next = allocator->lists[index];
        allocator->lists[index] = block;
    }
    return 1;
}

void *mk_alloc(MKAllocator *allocator, size_t block_size)
{
    if (!allocator || block_size == 0)
        return NULL;

    if (block_size > 2 * allocator->page_size)
        return allocate_large(allocator, block_size);

    size_t class_size = allocator->min_size;
    size_t index = 0;
    while (class_size < block_size) {
        class_size *= 2;
        index++;
    }

    if (!allocator->lists[index]) {
        if (!fill_class(allocator, index, class_size))
            return NULL;
    }

    FreeBlock *block = allocator->lists[index];
    allocator->lists[index] = block->next;
    return block;
}

void mk_free(MKAllocator *allocator, void *block)
{
    if (!allocator || !block)
        return;

    size_t page = (size_t)((char *)block - allocator->memory) / allocator->page_size;
    PageInfo *info = &allocator->pages[page];
    if (info->kind == PAGE_LARGE) {
        size_t count = info->page_count;
        for (size_t i = 0; i < count; i++) {
            allocator->pages[page + i].kind = PAGE_FREE;
            allocator->pages[page + i].page_count = 0;
        }
    } else if (info->kind > 0) {
        size_t index = (size_t)(info->kind - 1);
        FreeBlock *released = block;
        released->next = allocator->lists[index];
        allocator->lists[index] = released;
    }
}