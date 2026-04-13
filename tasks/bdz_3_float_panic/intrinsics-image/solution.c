#include <immintrin.h>

static inline __m256 p(__m256 r, __m256 g, __m256 b, __m256 x, int k) {
  switch (k) {
    case 0: return r;
    case 1: return g;
    case 2: return b;
    default: return x;
  }
}

static inline void w(float *d, __m128 a, __m128 b, __m128 c, __m128 e) {
  __m128 ab0 = _mm_unpacklo_ps(a, b);
  __m128 ab1 = _mm_unpackhi_ps(a, b);
  __m128 ce0 = _mm_unpacklo_ps(c, e);
  __m128 ce1 = _mm_unpackhi_ps(c, e);
  _mm_storeu_ps(d + 0, _mm_movelh_ps(ab0, ce0));
  _mm_storeu_ps(d + 4, _mm_movehl_ps(ce0, ab0));
  _mm_storeu_ps(d + 8, _mm_movelh_ps(ab1, ce1));
  _mm_storeu_ps(d + 12, _mm_movehl_ps(ce1, ab1));
}

void swap_line(const float *src, float *dst, unsigned n, const int order[4], float extra) {
  unsigned i = 0;
  const int o0 = order[0];
  const int o1 = order[1];
  const int o2 = order[2];
  const int o3 = order[3];

  const __m256 x = _mm256_set1_ps(extra);

  const __m256i ar = _mm256_setr_epi32(0, 3, 6, 0, 0, 0, 0, 0);
  const __m256i br = _mm256_setr_epi32(0, 0, 0, 1, 4, 7, 0, 0);
  const __m256i cr = _mm256_setr_epi32(0, 0, 0, 0, 0, 0, 2, 5);

  const __m256i ag = _mm256_setr_epi32(1, 4, 7, 0, 0, 0, 0, 0);
  const __m256i bg = _mm256_setr_epi32(0, 0, 0, 2, 5, 0, 0, 0);
  const __m256i cg = _mm256_setr_epi32(0, 0, 0, 0, 0, 0, 3, 6);

  const __m256i ab = _mm256_setr_epi32(2, 5, 0, 0, 0, 0, 0, 0);
  const __m256i bb = _mm256_setr_epi32(0, 0, 0, 3, 6, 0, 0, 0);
  const __m256i cb = _mm256_setr_epi32(0, 0, 0, 0, 0, 1, 4, 7);

  for (; i + 8 <= n; i += 8) {
    const float *s = src + 3 * i;
    float *d = dst + 4 * i;

    const __m256 a = _mm256_loadu_ps(s + 0);
    const __m256 b = _mm256_loadu_ps(s + 8);
    const __m256 c = _mm256_loadu_ps(s + 16);

    __m256 r = _mm256_permutevar8x32_ps(a, ar);
    r = _mm256_blend_ps(r, _mm256_permutevar8x32_ps(b, br), 0x38);
    r = _mm256_blend_ps(r, _mm256_permutevar8x32_ps(c, cr), 0xC0);

    __m256 g = _mm256_permutevar8x32_ps(a, ag);
    g = _mm256_blend_ps(g, _mm256_permutevar8x32_ps(b, bg), 0x18);
    g = _mm256_blend_ps(g, _mm256_permutevar8x32_ps(c, cg), 0xE0);

    __m256 z = _mm256_permutevar8x32_ps(a, ab);
    z = _mm256_blend_ps(z, _mm256_permutevar8x32_ps(b, bb), 0x1C);
    z = _mm256_blend_ps(z, _mm256_permutevar8x32_ps(c, cb), 0xE0);

    const __m256 q0 = p(r, g, z, x, o0);
    const __m256 q1 = p(r, g, z, x, o1);
    const __m256 q2 = p(r, g, z, x, o2);
    const __m256 q3 = p(r, g, z, x, o3);

    w(d + 0,
      _mm256_castps256_ps128(q0),
      _mm256_castps256_ps128(q1),
      _mm256_castps256_ps128(q2),
      _mm256_castps256_ps128(q3));

    w(d + 16,
      _mm256_extractf128_ps(q0, 1),
      _mm256_extractf128_ps(q1, 1),
      _mm256_extractf128_ps(q2, 1),
      _mm256_extractf128_ps(q3, 1));
  }

  for (; i < n; ++i) {
    float a[4];
    a[0] = src[3 * i + 0];
    a[1] = src[3 * i + 1];
    a[2] = src[3 * i + 2];
    a[3] = extra;
    dst[4 * i + 0] = a[o0];
    dst[4 * i + 1] = a[o1];
    dst[4 * i + 2] = a[o2];
    dst[4 * i + 3] = a[o3];
  }
}