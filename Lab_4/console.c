#include "console.h"
#include "convert_digits.h"

#include <stddef.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <errno.h>
#include <unistd.h>
#endif

enum LineStatus {
    LINE_END,
    LINE_OK,
    LINE_INVALID,
    LINE_ERROR
};

static enum LineStatus read_line(char *line, size_t capacity)
{
    size_t length = 0;
    int invalid = 0;

    for (;;) {
        char ch;
#ifdef _WIN32
        DWORD count;
        if (!ReadFile(GetStdHandle(STD_INPUT_HANDLE), &ch, 1, &count, NULL)) {
            if (GetLastError() != ERROR_BROKEN_PIPE) {
                return LINE_ERROR;
            }
            count = 0;
        }
#else
        ssize_t count;
        do {
            count = read(STDIN_FILENO, &ch, 1);
        } while (count < 0 && errno == EINTR);
        if (count < 0) {
            return LINE_ERROR;
        }
#endif
        if (count == 0 && length == 0 && !invalid) {
            return LINE_END;
        }
        if (count == 0 || ch == '\n') {
            break;
        }
        if (ch == '\0' || length + 1 == capacity) {
            invalid = 1;
        } else {
            line[length++] = ch;
        }
    }
    line[length] = '\0';
    return invalid ? LINE_INVALID : LINE_OK;
}

static int write_text(int to_error, const char *text)
{
    size_t remaining = 0;
    while (text[remaining] != '\0') {
        ++remaining;
    }

    while (remaining > 0) {
#ifdef _WIN32
        DWORD count;
        HANDLE output = GetStdHandle(to_error ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
        if (!WriteFile(output, text, (DWORD)remaining, &count, NULL) || count == 0) {
            return -1;
        }
#else
        ssize_t count = write(to_error ? STDERR_FILENO : STDOUT_FILENO,
                              text, remaining);
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count <= 0) {
            return -1;
        }
#endif
        text += count;
        remaining -= (size_t)count;
    }
    return 0;
}

static int write_line(int to_error, const char *text)
{
#ifdef _WIN32
    const char *newline = "\r\n";
#else
    const char *newline = "\n";
#endif
    if (write_text(to_error, text) < 0) {
        return -1;
    }
    return write_text(to_error, newline);
}

void console_error(const char *message)
{
    write_line(1, message);
}

int print_result(const char *text)
{
    if (write_line(0, text) < 0) {
        console_error("Output error");
        return -1;
    }
    return 0;
}

int print_number(int value)
{
    return print_result(convert_digits(value, 10));
}

static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
}

static const char *skip_spaces(const char *text)
{
    while (is_space(*text)) {
        ++text;
    }
    return text;
}

static int parse_int(const char **cursor, int *number)
{
    const char *text = skip_spaces(*cursor);
    int negative = *text == '-';
    unsigned int limit = negative ? 0u - (unsigned int)INT_MIN : INT_MAX;
    unsigned int value = 0;

    if (*text == '-' || *text == '+') {
        ++text;
    }
    if (*text < '0' || *text > '9') {
        return 0;
    }

    do {
        unsigned int digit = (unsigned int)(*text - '0');
        if (value > (limit - digit) / 10u) {
            return 0;
        }
        value = value * 10u + digit;
        ++text;
    } while (*text >= '0' && *text <= '9');

    if (*text != '\0' && !is_space(*text)) {
        return 0;
    }
    if (negative) {
        *number = value == limit ? INT_MIN : -(int)value;
    } else {
        *number = (int)value;
    }
    *cursor = skip_spaces(text);
    return 1;
}

int read_command(int *command, int *a, int *b)
{
    char line[128];

    for (;;) {
        enum LineStatus status = read_line(line, sizeof(line));
        if (status == LINE_END) {
            return 0;
        }
        if (status == LINE_ERROR) {
            console_error("Input error");
            return -1;
        }
        if (status == LINE_INVALID) {
            console_error("Invalid input line");
            continue;
        }

        const char *cursor = skip_spaces(line);
        if (*cursor == '\0') {
            continue;
        }
        if (!parse_int(&cursor, command)) {
            console_error("Invalid command");
            continue;
        }

        switch (*command) {
        case 0:
            if (*cursor == '\0') {
                return 1;
            }
            console_error("Invalid command");
            break;
        case 1:
            if (parse_int(&cursor, a) && parse_int(&cursor, b) &&
                *cursor == '\0' && *a > 0 && *b > 0) {
                return 1;
            }
            console_error("Expected: 1 <positive int> <positive int>");
            break;
        case 2:
            if (parse_int(&cursor, a) && *cursor == '\0') {
                return 1;
            }
            console_error("Expected: 2 <int>");
            break;
        default:
            console_error("Invalid command");
            break;
        }
    }
}