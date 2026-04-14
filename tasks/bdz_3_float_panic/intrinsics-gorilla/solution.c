#include <immintrin.h>

int gorilla(const int *a, int n, const int *b, int m) {
  if (n < m) {
    const int *t = a;
    a = b;
    b = t;
    int x = n;
    n = m;
    m = x;
  }

  int i = 0;
  int c = 0;

  for (int j = 0; j < m && i < n; ++j) {
    int x = b[j];
    __m256i v = _mm256_set1_epi32(x);

    while (i + 8 <= n) {
      __m256i y = _mm256_loadu_si256((const __m256i *)(a + i));
      __m256i z = _mm256_cmpgt_epi32(v, y);
      if (_mm256_movemask_epi8(z) == -1) {
        i += 8;
      } else {
        break;
      }
    }

    while (i < n && a[i] < x) {
      ++i;
    }

    if (i < n && a[i] == x) {
      ++c;
      ++i;
    }
  }

  return c;
}