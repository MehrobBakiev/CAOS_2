#include <assert.h>
#include <stdio.h>
#include <string.h>

int gcount(const char* buf, int n);

char buf[1 << 24];

int main() {
    assert(fgets(buf, sizeof(buf), stdin));
    int n = strlen(buf);
    int ans = gcount(buf, n);
    printf("%d\n", ans);
    // busy checksum
    unsigned res = 0;
    for (int i = 0; i < n; ++i) {
        int ans = gcount(&buf[i], n - i);
        res += ans ^ 0x77359407;
    }
    printf("%u\n", res);
}
