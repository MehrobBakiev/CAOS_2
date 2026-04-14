#include <immintrin.h>

void swap_line(const float *src, float *dst, unsigned n, const int order[4], float extra) {
  int a = order[0] & 3;
  int b = order[1] & 3;
  int c = order[2] & 3;
  int d = order[3] & 3;

  __m256i p = _mm256_setr_epi32(a, b, c, d, a + 3, b + 3, c + 3, d + 3);

  int ma = -(order[0] == 3);
  int mb = -(order[1] == 3);
  int mc = -(order[2] == 3);
  int md = -(order[3] == 3);

  __m256 m = _mm256_castsi256_ps(_mm256_setr_epi32(ma, mb, mc, md, ma, mb, mc, md));
  __m256 e = _mm256_set1_ps(extra);

  const float *s = src;
  float *t = dst;
  unsigned i = 0;

  for (; i + 1 < n; i += 2, s += 6, t += 8) {
    __m256 x = _mm256_loadu_ps(s);
    __m256 y = _mm256_permutevar8x32_ps(x, p);
    __m256 z = _mm256_or_ps(_mm256_andnot_ps(m, y), _mm256_and_ps(m, e));
    _mm256_storeu_ps(t, z);
  }

  if (i < n) {
    t[0] = order[0] == 3 ? extra : s[order[0]];
    t[1] = order[1] == 3 ? extra : s[order[1]];
    t[2] = order[2] == 3 ? extra : s[order[2]];
    t[3] = order[3] == 3 ? extra : s[order[3]];
  }
}