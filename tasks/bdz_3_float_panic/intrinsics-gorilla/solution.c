#include <immintrin.h>

int gorilla(const int *a, int n, const int *b, int m) {
  int i = 0;
  int j = 0;
  int c = 0;

  const __m256i p1 = _mm256_setr_epi32(1, 2, 3, 4, 5, 6, 7, 0);
  const __m256i p2 = _mm256_setr_epi32(2, 3, 4, 5, 6, 7, 0, 1);
  const __m256i p3 = _mm256_setr_epi32(3, 4, 5, 6, 7, 0, 1, 2);
  const __m256i p4 = _mm256_setr_epi32(4, 5, 6, 7, 0, 1, 2, 3);
  const __m256i p5 = _mm256_setr_epi32(5, 6, 7, 0, 1, 2, 3, 4);
  const __m256i p6 = _mm256_setr_epi32(6, 7, 0, 1, 2, 3, 4, 5);
  const __m256i p7 = _mm256_setr_epi32(7, 0, 1, 2, 3, 4, 5, 6);

  while (i + 8 <= n && j + 8 <= m) {
    __m256i x = _mm256_loadu_si256((const __m256i *)(a + i));
    __m256i y = _mm256_loadu_si256((const __m256i *)(b + j));

    __m256i r = _mm256_cmpeq_epi32(x, y);
    r = _mm256_or_si256(r, _mm256_cmpeq_epi32(x, _mm256_permutevar8x32_epi32(y, p1)));
    r = _mm256_or_si256(r, _mm256_cmpeq_epi32(x, _mm256_permutevar8x32_epi32(y, p2)));
    r = _mm256_or_si256(r, _mm256_cmpeq_epi32(x, _mm256_permutevar8x32_epi32(y, p3)));
    r = _mm256_or_si256(r, _mm256_cmpeq_epi32(x, _mm256_permutevar8x32_epi32(y, p4)));
    r = _mm256_or_si256(r, _mm256_cmpeq_epi32(x, _mm256_permutevar8x32_epi32(y, p5)));
    r = _mm256_or_si256(r, _mm256_cmpeq_epi32(x, _mm256_permutevar8x32_epi32(y, p6)));
    r = _mm256_or_si256(r, _mm256_cmpeq_epi32(x, _mm256_permutevar8x32_epi32(y, p7)));

    c += __builtin_popcount((unsigned)_mm256_movemask_epi8(r)) >> 2;

    int u = a[i + 7];
    int v = b[j + 7];

    if (u <= v) {
      i += 8;
    }
    if (v <= u) {
      j += 8;
    }
  }

  while (i < n && j < m) {
    if (a[i] < b[j]) {
      ++i;
    } else if (a[i] > b[j]) {
      ++j;
    } else {
      ++c;
      ++i;
      ++j;
    }
  }

  return c;
}