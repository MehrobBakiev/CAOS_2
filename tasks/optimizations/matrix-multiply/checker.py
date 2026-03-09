#!/usr/bin/python3

import sys


template = '''
#include <stdio.h>
#include <stdlib.h>

#define N 1024

void mul(int *A, int *B, int *res) {
    for (int i = 0; i != N; ++i) {
        int s = 0;
        for (int j = 0; j != N; ++j) {
            s += A[j] * B[j * N + i];
        }
        res[i] = s;
    }
}

int main() {
    int *A = calloc(N * N, sizeof(*A));
    int *B = calloc(N, sizeof(*A));
    int *C = calloc(N, sizeof(*A));

    srand(42);

    for (int i = 0; i != 1024; ++i) {
        B[i] = rand();
        for (int j = 0; j != 1024; ++j) {
            A[i * N + j] = rand();
        }
    }

    for (int i = 0; i != 64; ++i) {
        mul(B, A, C);
        mul(C, A, B);
    }

    for (int i = 0; i != 1024; ++i) {
        printf("%d ", B[i] % 4);
    }
    printf("\\n");

    free(A);
    free(B);
    free(C);
}
'''.strip().split('\n')


def main():
    if len(sys.argv) < 2:
        print(f'Invalid number of arguments. Usage: {sys.argv[0]} <filename>')
        exit(1)

    with open(sys.argv[1], 'r') as f:
        data = f.read().strip().split('\n')

    if len(data) != len(template):
        print("Length missmatch", len(data), len(template))
        for i in range(min(len(data), len(template))):
            if data[i] != template[i]:
                print('First mismatch in line', i, '\n-', data[i], '!=', template[i])
                break
        return 1

    unmet = [i for i in range(len(data)) if data[i] != template[i]]

    if not unmet:
        return 0
    if len(unmet) > 1:
        print("Lines diff:", *unmet)
        return 1

    line = data[unmet[0]]
    ref = template[unmet[0]]
    for elem in ';{}':
        if line.count(elem) != ref.count(elem):
            print(elem, 'count missmatch')
            return 1
    for elem in ['return', 'goto', 'pragma']:
        if elem in line:
            print('Found', elem)
            return 1
    return 0


if __name__ == '__main__':
    exit(main())
