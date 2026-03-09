#include <stdio.h>

long long process() {
    long long x;
    scanf("%lld", &x);
    if (x == 0) {
        return 42;
    } else if (x < 0) {
        return x + 7;
    } else {
        return x <<= 1;
    }
}
