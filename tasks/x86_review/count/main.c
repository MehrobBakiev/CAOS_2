#include <stdio.h>
#include <string.h>

size_t count(char *buf);

int main() {
    char buf[128];
    while (scanf("%127s", buf) == 1) {
        if (strcmp(buf, "EMPTY") == 0) {
            buf[0] = '\0';
        }
        printf("%zu\n", count(buf));
    }
}
