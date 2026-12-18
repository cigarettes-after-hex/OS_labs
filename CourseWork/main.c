#include "best_fit.h"
#include "mckusick_karels.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#define MEMORY_SIZE (2 * 1024 * 1024)
#define SLOTS 8192
#define REPEATS 5
#define MIXED_SLOTS 4096
#define MIXED_ROUNDS 8

typedef enum {
    BEST_FIT,
    MCKUSICK_KARELS
} Algorithm;

typedef enum {
    EQUAL,
    DIFFERENT,
    MIXED
} Scenario;

static const char *algorithm_names[] = {"Best Fit", "McKusick-Karels"};
static const char *scenario_names[] = {"Equal", "Different", "Mixed"};

typedef struct {
    void *ptr;
    size_t size;
} Slot;

typedef struct {
    size_t attempts, success, frees;
    size_t current, peak;
    uint64_t alloc_ns, free_ns;
} Result;

static void *create_allocator(Algorithm algorithm, void *memory)
{
    if (algorithm == BEST_FIT)
        return bf_createMemoryAllocator(memory, MEMORY_SIZE);
    return mk_createMemoryAllocator(memory, MEMORY_SIZE);
}

static void *allocate_block(Algorithm algorithm, void *allocator, size_t size)
{
    if (algorithm == BEST_FIT)
        return bf_alloc(allocator, size);
    return mk_alloc(allocator, size);
}

static void free_block(Algorithm algorithm, void *allocator, void *block)
{
    if (algorithm == BEST_FIT)
        bf_free(allocator, block);
    else
        mk_free(allocator, block);
}

static uint64_t now_ns(void)
{
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    return (uint64_t)time.tv_sec * 1000000000ULL + (uint64_t)time.tv_nsec;
}

static void *reserve_memory(void)
{
    void *memory = mmap(NULL, MEMORY_SIZE, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED) {
        perror("mmap");
        exit(EXIT_FAILURE);
    }
    memset(memory, 0, MEMORY_SIZE);
    return memory;
}

static void release_memory(void *memory)
{
    if (munmap(memory, MEMORY_SIZE) != 0) {
        perror("munmap");
        exit(EXIT_FAILURE);
    }
}

static void check_block(void *memory, Slot slot)
{
    assert(slot.ptr != NULL);
    uintptr_t address = (uintptr_t)slot.ptr;
    assert(address % _Alignof(max_align_t) == 0);
    assert(address >= (uintptr_t)memory);
    assert(slot.size <= MEMORY_SIZE);
    assert(address - (uintptr_t)memory <= MEMORY_SIZE - slot.size);
}

static void check_data(Slot slots[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        unsigned char *data = slots[i].ptr;
        for (size_t j = 0; j < slots[i].size; j++)
            assert(data[j] == (unsigned char)i);
    }
}

static void test_blocks(Algorithm algorithm, void *allocator, void *memory)
{
    enum { TEST_COUNT = 128 };
    Slot slots[TEST_COUNT];
    for (size_t i = 0; i < TEST_COUNT; i++) {
        slots[i].size = 1 + i * 19;
        slots[i].ptr = allocate_block(algorithm, allocator, slots[i].size);
        check_block(memory, slots[i]);
        for (size_t j = 0; j < i; j++) {
            uintptr_t start = (uintptr_t)slots[i].ptr;
            uintptr_t previous = (uintptr_t)slots[j].ptr;
            assert(start + slots[i].size <= previous ||
                   previous + slots[j].size <= start);
        }
        memset(slots[i].ptr, (int)i, slots[i].size);
    }
    check_data(slots, TEST_COUNT);
    for (size_t i = 0; i < TEST_COUNT; i++)
        free_block(algorithm, allocator, slots[i].ptr);

    void *block = allocate_block(algorithm, allocator, 64);
    assert(block != NULL);
    free_block(algorithm, allocator, block);
    void *again = allocate_block(algorithm, allocator, 64);
    assert(again == block);
    free_block(algorithm, allocator, again);
}

static void test_exhaustion(Algorithm algorithm, void *allocator)
{
    void *full[SLOTS];
    size_t count = 0;
    while (count < SLOTS) {
        void *block = allocate_block(algorithm, allocator, 1024);
        if (!block)
            break;
        full[count++] = block;
    }
    assert(count > 0 && count < SLOTS);
    free_block(algorithm, allocator, full[0]);
    full[0] = allocate_block(algorithm, allocator, 1024);
    assert(full[0] != NULL);
    for (size_t i = 0; i < count; i++)
        free_block(algorithm, allocator, full[i]);
}

static void test_allocator(Algorithm algorithm)
{
    void *memory = reserve_memory();
    void *allocator = create_allocator(algorithm, memory);
    assert(allocator != NULL);
    assert(allocate_block(algorithm, allocator, 0) == NULL);
    assert(allocate_block(algorithm, allocator, SIZE_MAX) == NULL);
    assert(allocate_block(algorithm, allocator, MEMORY_SIZE) == NULL);
    free_block(algorithm, allocator, NULL);
    test_blocks(algorithm, allocator, memory);
    test_exhaustion(algorithm, allocator);
    release_memory(memory);
}

static void test_best_fit(void)
{
    void *memory = reserve_memory();
    BestFitAllocator *allocator = bf_createMemoryAllocator(memory, MEMORY_SIZE);
    assert(allocator != NULL);

    void *p1 = bf_alloc(allocator, 256);
    void *p2 = bf_alloc(allocator, 32);
    void *p3 = bf_alloc(allocator, 128);
    void *p4 = bf_alloc(allocator, 32);
    assert(p1 && p2 && p3 && p4);
    bf_free(allocator, p1);
    bf_free(allocator, p3);
    void *best = bf_alloc(allocator, 100);
    assert(best == p3);
    bf_free(allocator, best);
    bf_free(allocator, p2);
    bf_free(allocator, p4);
    void *big = bf_alloc(allocator, MEMORY_SIZE - 128);
    assert(big != NULL);
    bf_free(allocator, big);
    release_memory(memory);
}

static void test_mckusick_karels(void)
{
    void *memory = reserve_memory();
    MKAllocator *allocator = mk_createMemoryAllocator(memory, MEMORY_SIZE);
    assert(allocator != NULL);

    long system_page = sysconf(_SC_PAGESIZE);
    assert(system_page > 0);
    size_t page = (size_t)system_page;
    void *p1 = mk_alloc(allocator, 2 * page + 1);
    void *p2 = mk_alloc(allocator, 2 * page + 1);
    assert(p1 && p2);
    assert((uintptr_t)p2 - (uintptr_t)p1 == 3 * page);
    mk_free(allocator, p1);
    mk_free(allocator, p2);
    void *big = mk_alloc(allocator, 6 * page);
    assert(big == p1);
    mk_free(allocator, big);
    void *small = mk_alloc(allocator, page + 1);
    assert(small != NULL);
    mk_free(allocator, small);
    void *again = mk_alloc(allocator, page + 1);
    assert(again == small);
    mk_free(allocator, again);
    release_memory(memory);
}

static size_t request_size(size_t index, size_t round, Scenario scenario)
{
    static const size_t small[] = {16, 17, 32, 63, 64, 100, 128, 200,
                                   256, 300, 512, 600, 768, 1023};
    static const size_t large[] = {4096, 4097, 8192, 8193, 12000, 16384};
    if (scenario == EQUAL)
        return 256;
    size_t small_count = sizeof(small) / sizeof(small[0]);
    size_t large_count = sizeof(large) / sizeof(large[0]);
    if (index % 32 == 0)
        return large[(index / 32 + round) % large_count];
    return small[(index + round) % small_count];
}

static void test_mixed(Algorithm algorithm)
{
    enum { COUNT = 256 };
    Slot slots[COUNT] = {0};
    void *memory = reserve_memory();
    void *allocator = create_allocator(algorithm, memory);
    assert(allocator != NULL);
    for (size_t round = 0; round < 12; round++) {
        for (size_t i = 0; i < COUNT; i++) {
            if (slots[i].ptr && i % 4 == round % 4) {
                free_block(algorithm, allocator, slots[i].ptr);
                slots[i].ptr = NULL;
            }
            if (!slots[i].ptr) {
                slots[i].size = request_size(i, round, MIXED);
                slots[i].ptr = allocate_block(algorithm, allocator, slots[i].size);
                check_block(memory, slots[i]);
                memset(slots[i].ptr, (int)i, slots[i].size);
            }
        }
        check_data(slots, COUNT);
    }
    for (size_t i = 0; i < COUNT; i++)
        free_block(algorithm, allocator, slots[i].ptr);
    release_memory(memory);
}

static void allocate_batch(Algorithm algorithm, void *allocator, Slot slots[],
                           size_t first, size_t stride, size_t count,
                           size_t round, Scenario scenario, Result *result)
{
    for (size_t i = first; i < count; i += stride)
        slots[i].size = request_size(i, round, scenario);

    uint64_t start = now_ns();
    if (algorithm == BEST_FIT) {
        for (size_t i = first; i < count; i += stride)
            slots[i].ptr = bf_alloc(allocator, slots[i].size);
    } else {
        for (size_t i = first; i < count; i += stride)
            slots[i].ptr = mk_alloc(allocator, slots[i].size);
    }
    result->alloc_ns += now_ns() - start;

    for (size_t i = first; i < count; i += stride) {
        result->attempts++;
        if (slots[i].ptr) {
            result->success++;
            result->current += slots[i].size;
        }
    }
    if (result->current > result->peak)
        result->peak = result->current;
}

static void free_batch(Algorithm algorithm, void *allocator, Slot slots[],
                       size_t first, size_t stride, size_t count, Result *result)
{
    void *to_free[SLOTS];
    size_t free_count = 0;
    for (size_t i = first; i < count; i += stride) {
        if (slots[i].ptr) {
            to_free[free_count++] = slots[i].ptr;
            result->current -= slots[i].size;
            slots[i].ptr = NULL;
        }
    }
    if (free_count != 0) {
        uint64_t start = now_ns();
        if (algorithm == BEST_FIT) {
            for (size_t i = 0; i < free_count; i++)
                bf_free(allocator, to_free[i]);
        } else {
            for (size_t i = 0; i < free_count; i++)
                mk_free(allocator, to_free[i]);
        }
        result->free_ns += now_ns() - start;
        result->frees += free_count;
    }
}

static Result run_benchmark(Algorithm algorithm, Scenario scenario)
{
    Slot slots[SLOTS] = {0};
    Result result = {0};
    void *memory = reserve_memory();
    void *allocator = create_allocator(algorithm, memory);
    if (!allocator) {
        release_memory(memory);
        fprintf(stderr, "Cannot create allocator\n");
        exit(EXIT_FAILURE);
    }

    size_t count = SLOTS;
    if (scenario != EQUAL)
        count = MIXED_SLOTS;
    allocate_batch(algorithm, allocator, slots, 0, 1, count, 0, scenario, &result);
    if (scenario == MIXED) {
        for (size_t round = 1; round <= MIXED_ROUNDS; round++) {
            size_t first = (round - 1) % 4;
            free_batch(algorithm, allocator, slots, first, 4, count, &result);
            allocate_batch(algorithm, allocator, slots, first, 4, count, round, scenario, &result);
        }
    }
    free_batch(algorithm, allocator, slots, 0, 1, count, &result);
    assert(result.current == 0 && result.frees == result.success);
    assert(result.peak <= MEMORY_SIZE);
    release_memory(memory);
    return result;
}

static void add_result(Result *total, Result one)
{
    total->attempts += one.attempts;
    total->success += one.success;
    total->frees += one.frees;
    total->alloc_ns += one.alloc_ns;
    total->free_ns += one.free_ns;
    total->peak += one.peak;
}

static void print_result(Scenario scenario, Algorithm algorithm, Result result)
{
    double average_peak = (double)result.peak / REPEATS;
    double utilization = average_peak / MEMORY_SIZE * 100;
    double alloc_time = (double)result.alloc_ns / result.attempts;
    double free_time = 0;
    if (result.frees > 0)
        free_time = (double)result.free_ns / result.frees;
    printf("%-10s %-16s %10zu %10zu %8.2f %12.2f %12.2f\n",
           scenario_names[scenario], algorithm_names[algorithm],
           result.attempts, result.success, utilization, alloc_time, free_time);
}

static void compare_scenario(Scenario scenario)
{
    Result best_fit = {0};
    Result mckusick_karels = {0};
    for (int repeat = 0; repeat < REPEATS; repeat++) {
        if (repeat % 2 == 0) {
            add_result(&best_fit, run_benchmark(BEST_FIT, scenario));
            add_result(&mckusick_karels, run_benchmark(MCKUSICK_KARELS, scenario));
        } else {
            add_result(&mckusick_karels, run_benchmark(MCKUSICK_KARELS, scenario));
            add_result(&best_fit, run_benchmark(BEST_FIT, scenario));
        }
    }
    print_result(scenario, BEST_FIT, best_fit);
    print_result(scenario, MCKUSICK_KARELS, mckusick_karels);
}

int main(void)
{
    test_allocator(BEST_FIT);
    test_best_fit();
    test_mixed(BEST_FIT);
    printf("Best Fit: correctness tests passed\n");

    test_allocator(MCKUSICK_KARELS);
    test_mckusick_karels();
    test_mixed(MCKUSICK_KARELS);
    printf("McKusick-Karels: correctness tests passed\n");

    printf("\nArena: %d bytes; page: %ld bytes; repeats: %d\n",
           MEMORY_SIZE, sysconf(_SC_PAGESIZE), REPEATS);
    printf("%-10s %-16s %10s %10s %8s %12s %12s\n", "Scenario", "Algorithm",
           "Attempts", "Success", "Util(%)", "Alloc(ns)", "Free(ns)");

    compare_scenario(EQUAL);
    compare_scenario(DIFFERENT);
    compare_scenario(MIXED);
    return 0;
}