#include <stdio.h>
#include <string.h>

extern void execute_command(const char *transcribed_text);

int main() {
    execute_command(" open youtube");
    return 0;
}
