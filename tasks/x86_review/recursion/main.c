#include <stdio.h>

unsigned long long ackermann(unsigned long long m, unsigned long long n);

int main() {
    unsigned k;
    scanf("%u", &k);
    while (k--) {
        unsigned long long m, n;
        if (scanf("%llu %llu", &m, &n) != 2) {
            return 1;
        }
        printf("%llu\n", ackermann(m, n));
    }
}
