#include "console.h"
#include "contracts.h"

int main(void)
{
    int command, a, b;
    int input;

    while ((input = read_command(&command, &a, &b)) > 0) {
        switch (command) {
        case 1:
            if (print_number(gcd(a, b)) < 0) {
                return 1;
            }
            break;
        case 2:
            if (print_result(convert(a)) < 0) {
                return 1;
            }
            break;
        default:
            console_error("Invalid command");
            break;
        }
    }

    return input < 0;
}