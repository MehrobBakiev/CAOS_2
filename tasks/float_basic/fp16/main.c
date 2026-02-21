#include <stdio.h>
#include <stdint.h>
#include <string.h>

uint16_t fp16_cast(unsigned int x);
uint16_t fp16_mul2(uint16_t x);
uint16_t fp16_div2(uint16_t x);
uint16_t fp16_neg(uint16_t x);
uint16_t fp16_add(uint16_t x, uint16_t y);
int fp16_cmp(uint16_t x, uint16_t y);

int main() {
    uint16_t stack[16] = {0};
    uint16_t *top = stack;

    char cmd[32];
    while (scanf("%31s", cmd) == 1) {
        if (strcmp(cmd, "cast") == 0) {
            unsigned v;
            if (scanf("%u", &v) != 1) {
                printf("No integer\n");
                return 1;
            }
            ++top;
            *top = fp16_cast(v);
        } else if (strcmp(cmd, "mul2") == 0) {
            *top = fp16_mul2(*top);
        } else if (strcmp(cmd, "div2") == 0) {
            *top = fp16_div2(*top);
        } else if (strcmp(cmd, "neg") == 0) {
            *top = fp16_neg(*top);
        } else if (strcmp(cmd, "add") == 0) {
            uint16_t sec = *top;
            --top;
            *top = fp16_add(*top, sec);
        } else if (strcmp(cmd, "cmp") == 0) {
            uint16_t sec = *top;
            --top;
            printf("%d\n", fp16_cmp(*top, sec));
        } else {
            printf("Unknown\n");
            return 1;
        }
        printf("%04X\n", *top);
    }
}
