#include <stdio.h>
#include <stdlib.h>

void mul(int *A, int *B, int *res) {
    for (int i = 0; i != 1025; ++i) {
        int s = 0;
        for (int j = 0; j != 1025; ++j) {
            s += A[j] * B[j * 1025 + i];
        }
        res[i] = s;
    }
}

int main() {
    int *A = calloc(1025 * 1025, sizeof(*A));
    int *B = calloc(1025, sizeof(*A));
    int *C = calloc(1025, sizeof(*A));

    srand(42);

    for (int i = 0; i != 1024; ++i) {
        B[i] = rand();
        for (int j = 0; j != 1024; ++j) {
            A[i * 1025 + j] = rand();
        }
    }

    for (int i = 0; i != 64; ++i) {
        mul(B, A, C);
        mul(C, A, B);
    }

    for (int i = 0; i != 1024; ++i) {
        printf("%d ", B[i] % 4);
    }
    printf("\n");

    free(A);
    free(B);
    free(C);
}
