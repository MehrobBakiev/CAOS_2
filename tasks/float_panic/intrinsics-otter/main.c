#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void otter_rush(char *arr, int n);

int main() {
    int n;
    assert(scanf("%d", &n));
    char *arr = malloc(n);
    for (int i = 0; i < n; ++i) {
        int c;
        assert(scanf("%d", &c));
        assert(0 <= c && c < 6);
        arr[i] = c;
    }
    for (int l, r; scanf("%d %d", &l, &r) != EOF;) {
        --l;
        assert(0 <= l && l < n);
        assert(l < r && r <= n);
        otter_rush(arr + l, r - l);
    }
    for (int i = 0; i < n; ++i) {
        printf("%d ", arr[i]);
    }
    printf("\n");
}
