#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void wrap(int n, const float *, const float *, float *);

int main(void)
{
    int n;
    float *a, *b;
    float res;
    assert(scanf("%d", &n) == 1);
    if (n < 0 || n > 500000) abort();
    if (!n) {
        a = malloc(sizeof(*a));
        b = malloc(sizeof(*b));
    } else {
        a = malloc(n * sizeof(*a));
        b = malloc(n * sizeof(*b));
    }
    if (n < 10000) {
        for (int i = 0; i < n; ++i) {
            assert(scanf("%f", &a[i]) == 1);
        }
        for (int i = 0; i < n; ++i) {
            assert(scanf("%f", &b[i]) == 1);
        }
    } else {
        for (int i = 0; i < n; ++i) {
            a[i] = 1.f;
            b[i] = 2.f;
        }
    }

    wrap(n, a, b, &res);
    printf("%a\n", res);
    for (int i = n - 1; i > 0; --i) {
        wrap(i, a + (n - i), b + (n - i), &res);
        printf("%a\n", res);
    }
    free(a);
    free(b);
}
