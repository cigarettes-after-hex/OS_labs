#ifndef CONVERT_DIGITS_H
#define CONVERT_DIGITS_H

#include <limits.h>
#include <stddef.h>

static char *convert_digits(int x, unsigned int base)
{
    static char buffer[sizeof(int) * CHAR_BIT + 2];
    size_t position = sizeof(buffer) - 1;
    unsigned int magnitude = (unsigned int)x;
    if (x < 0) {
        magnitude = (unsigned int)(-(x + 1)) + 1u;
    }

    buffer[position] = '\0';
    do {
        --position;
        buffer[position] = (char)('0' + magnitude % base);
        magnitude /= base;
    } while (magnitude != 0);

    if (x < 0) {
        --position;
        buffer[position] = '-';
    }

    return &buffer[position];
}

#endif