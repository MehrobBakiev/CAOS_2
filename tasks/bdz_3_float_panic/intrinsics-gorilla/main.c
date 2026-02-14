#include <stdio.h>

#define MAXN 3000
#define MAXM 200

int N;
int A[MAXN][MAXM];
int sz[MAXN], res[MAXN];

int gorilla(const int *arr, int n, const int *brr, int m);

void solve() {
    for (int i = 0; i < N; ++i)
        for (int j = i + 1; j < N; ++j) {
            int cur = gorilla(A[i], sz[i], A[j], sz[j]);
            res[i] += cur;
            res[j] += cur;
        }
}

int main() {
    if (scanf("%d", &N) != 1) {
        printf("Input failed");
        return 1;
    }
    for (int i = 0; i < N; ++i) {
        if (scanf("%d", sz + i) != 1) {
            printf("Input failed");
            return 1;
        }
        for (int j = 0; j < sz[i]; ++j) {
            if (scanf("%d", A[i] + j) != 1) {
                printf("Input failed");
                return 1;
            }
        }
    }
    solve();
    for (int i = 0; i < N; ++i)
        printf("%d\n", res[i]);
}
