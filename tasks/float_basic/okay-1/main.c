#include <stdio.h>
#include "../../common-files/simpleasan.h"

void wrap(double a, double b, double *r);

int main(void)
{
    double a, b;
    // r is 8-byte aligned (mova* instructions will fail, but they shouldn't be used anyway)
    double *r = malloc_protected(sizeof(*r));
    while (scanf("%lf%lf", &a, &b) == 2) {
        wrap(a, b, r);
        printf("%.10g\n", *r);
    }
    free_protected(r);
    return 0;
}
