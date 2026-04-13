#include <immintrin.h>

static inline __m128 s(__m128 r, __m128 g, __m128 b, __m128 x, int k) {
  return k == 0 ? r : k == 1 ? g : k == 2 ? b : x;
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
  int o0 = order[0];
  int o1 = order[1];
  int o2 = order[2];
  int o3 = order[3];
  __m128 x = _mm_set1_ps(extra);
  __m128i p = _mm_setr_epi32(0, 3, 6, 9);

  for (; i + 4 <= n; i += 4) {
    const float *q = src + 3 * i;
    float *t = dst + 4 * i;

    __m128 r = _mm_i32gather_ps(q + 0, p, 4);
    __m128 g = _mm_i32gather_ps(q + 1, p, 4);
    __m128 b = _mm_i32gather_ps(q + 2, p, 4);

    w(t, s(r, g, b, x, o0), s(r, g, b, x, o1), s(r, g, b, x, o2), s(r, g, b, x, o3));
  }

  for (; i < n; ++i) {
    float a[4] = {src[3 * i + 0], src[3 * i + 1], src[3 * i + 2], extra};
    dst[4 * i + 0] = a[o0];
    dst[4 * i + 1] = a[o1];
    dst[4 * i + 2] = a[o2];
    dst[4 * i + 3] = a[o3];
  }
}