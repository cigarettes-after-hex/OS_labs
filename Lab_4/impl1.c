#include "contracts.h"
#include "convert_digits.h"

int gcd(int a, int b)
{
    if (a < 1 || b < 1) {
        return 0;
    }

    while (b != 0) {
        int remainder = a % b;
        a = b;
        b = remainder;
    }

    return a;
}

char *convert(int x)
{
    return convert_digits(x, 2);
}