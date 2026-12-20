# Operating Systems - Coursework

### Variant 20

## Compiling

```bash
make all CC=gcc
```

## Running

```bash
./allocator_test
```

The program runs all correctness and performance tests automatically.
No user input is required.

## Example

```text
Best Fit: correctness tests passed
McKusick-Karels: correctness tests passed

Arena: 2097152 bytes; page: 4096 bytes; repeats: 5

Scenario   Algorithm          Attempts    Success  Util(%)    Alloc(ns)     Free(ns)
Equal      Best Fit              40960      38550    94.12         8.76         2.65
Equal      McKusick-Karels       40960      40720    99.41        12.45         7.49
Different  Best Fit              20480      18300    96.57        42.59        10.28
Different  McKusick-Karels       20480      16345    82.63        57.94         6.45
Mixed      Best Fit              61440      56615    96.57       725.92      1070.45
Mixed      McKusick-Karels       61440      47215    82.63        54.78         6.82
```

## Test Scenarios

- `Equal` - allocation of blocks of the same size.
- `Different` - allocation of blocks of different sizes.
- `Mixed` - alternating allocation and deallocation of blocks.

## Important

- Run the program on Linux.
- Each allocator uses a 2 MiB memory area allocated through `mmap()`.
- Best Fit selects the smallest suitable free block.
- McKusick-Karels uses size classes for small blocks and whole pages for large blocks.
- Each test scenario is repeated five times.
- `Util(%)` shows average peak memory utilization.
- `Alloc(ns)` and `Free(ns)` show average operation times in nanoseconds.
- Execution times may vary between runs.

## Cleaning

```bash
make clean
```
