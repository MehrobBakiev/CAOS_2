#include <stdio.h>
#include <stdlib.h>

void swap_line(const float *src, float *dst, unsigned n, const int order[4], float extra);

int main() {
    char type;
    unsigned n;
    float extra;
    if (scanf("%c %u %f", &type, &n, &extra) != 3) {
        return 1;
    }
    float *src = malloc(sizeof(*src) * (4 * n + 32));
    float *dst = malloc(sizeof(*dst) * (4 * n + 32));
    src += 16;
    dst += 16;

    int order[4];
    if (scanf("%d %d %d %d", order, order + 1, order + 2, order + 3) != 4) {
        return 1;
    }

    for (unsigned i = 0; i != 3 * n; ++i) {
        if (scanf("%f", src + i) != 1) {
            return 1;
        }
    }
    if (type == 'c') {
        swap_line(src, dst, n, order, extra);
    } else if (type == 'p') {
        unsigned count;
        if (scanf("%u", &count) != 1) {
            return 1;
        }
        int order2[4] = {0, 1, 2, 0};
        while (--count) {
            swap_line(src, dst, n, order, extra);
            swap_line(dst, src, n, order2, extra);
        }
    } else {
        return 1;
    }
    for (unsigned i = 0; i != 4 * n; ++i) {
        printf("%f ", dst[i]);
    }
    printf("\n");
}
