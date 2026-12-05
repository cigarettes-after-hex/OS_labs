#ifndef CONSOLE_H
#define CONSOLE_H


int read_command(int *command, int *a, int *b);
int print_result(const char *text);
int print_number(int value);
void console_error(const char *message);

#endif