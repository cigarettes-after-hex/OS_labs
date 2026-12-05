# Operating Systems - Lab 4

### Variant 25

## Compiling

```bash
make all CC=gcc
```

## Running

```bash
./program1
```

```bash
./program2
```

Run the programs separately. Press `Ctrl + D` on an empty line to finish input.

## Example

Run `./program1` and enter the commands one line at a time.

```text
1 48 18
6
2 10
1010
2 -10
-1010
```

## Switching Libraries

Run `./program2` and enter `0` to switch between the two libraries.

```text
2 10
1010
0
Implementation 2
1 48 18
6
2 10
101
0
Implementation 1
2 10
1010
```

## Important

- Run the programs from the directory containing `libimpl1.so` and `libimpl2.so`.
- `1 a b` finds the greatest common divisor of two positive integers.
- `2 x` converts an integer to binary or ternary.
- The first library uses Euclid's algorithm and converts to binary. The second uses trial division and converts to ternary.
- `program1` is linked with the first library at build time. `program2` loads the libraries at runtime.
- Command `0` is available only in `program2`.
