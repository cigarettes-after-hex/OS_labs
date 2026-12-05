#include "contracts.h"
#include "convert_digits.h"

int gcd(int a, int b)
{
    if (a < 1 || b < 1) {
        return 0;
    }

    int divisor = a < b ? a : b;
    while (a % divisor != 0 || b % divisor != 0) {
        --divisor;
    }

    return divisor;
}

char *convert(int x)
{
    return convert_digits(x, 3);
}