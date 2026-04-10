#include <immintrin.h>

__attribute__((target("avx2")))
void otter_rush(char *a, int n) {
  int i = 0;
  __m256i t = _mm256_setr_epi8(
    0, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
  );

  for (; i + 31 < n; i += 32) {
    __m256i x = _mm256_loadu_si256((const __m256i *)(a + i));
    x = _mm256_shuffle_epi8(t, x);
    _mm256_storeu_si256((__m256i *)(a + i), x);
  }

  for (; i < n; ++i) {
    a[i] = (char)((a[i] * 5) % 6);
  }
}