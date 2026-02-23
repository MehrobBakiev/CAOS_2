#include <stdint.h>

static inline int n(uint16_t x) {
  if ((x & 0x7c00u) != 0x7c00u) { return 0; }
  if ((x & 0x03ffu) == 0) { return 0; }
  return 1;
}

static inline int b(uint32_t x) {
  return 31 - __builtin_clz(x);
}

static inline uint32_t u(uint32_t v, int k) {
  uint32_t t, r, h;
  if (k <= 0) { return v; }
  if (k >= 32) {
    if (v) { return 1u; }
    return 0u;
  }
  t = v >> k;
  r = v & ((1u << k) - 1u);
  h = 1u << (k - 1);
  if (r > h) {
    t++;
  } else if (r == h) {
    if (t & 1u) { t++; }
  }
  return t;
}

static inline uint32_t s(uint32_t v, int k) {
  uint32_t m, r;
  if (k <= 0) { return v; }
  if (k >= 32) {
    if (v) { return 1u; }
    return 0u;
  }
  m = (1u << k) - 1u;
  r = v & m;
  v >>= k;
  if (r) { v |= 1u; }
  return v;
}

uint16_t fp16_cast(unsigned int x) {
  int p, e;
  uint32_t a;
  if (!x) { return 0; }
  p = b((uint32_t)x);
  e = p + 15;
  if (e >= 31) { return 0x7c00u; }

  if (p <= 10) {
    a = ((uint32_t)x) << (10 - p);
  } else {
    a = u((uint32_t)x, p - 10);
    if (a == 0x800u) {
      a >>= 1;
      e++;
      if (e >= 31) { return 0x7c00u; }
    }
  }
  return (uint16_t)((e << 10) | (a & 0x03ffu));
}

uint16_t fp16_mul2(uint16_t x) {
  uint16_t sgn, e, f;
  uint32_t t;
  sgn = x & 0x8000u;
  e = (x >> 10) & 31u;
  f = x & 0x03ffu;

  if (e == 31u) { return x; }

  if (e == 0u) {
    if (!f) { return x; }
    t = (uint32_t)f << 1;
    if (t & 0x400u) { return (uint16_t)(sgn | (1u << 10) | (t & 0x03ffu)); }
    return (uint16_t)(sgn | (uint16_t)t);
  }

  e++;
  if (e == 31u) { return (uint16_t)(sgn | 0x7c00u); }
  return (uint16_t)(sgn | (e << 10) | f);
}

uint16_t fp16_div2(uint16_t x) {
  uint16_t sgn, e, f;
  uint32_t v, t, r;
  sgn = x & 0x8000u;
  e = (x >> 10) & 31u;
  f = x & 0x03ffu;

  if (e == 31u) { return x; }

  if (e == 0u) {
    if (!f) { return x; }
    v = f;
    t = v >> 1;
    r = v & 1u;
    if (r && (t & 1u)) { t++; }
    return (uint16_t)(sgn | (uint16_t)t);
  }

  if (e == 1u) {
    v = 0x400u | f;
    t = v >> 1;
    r = v & 1u;
    if (r && (t & 1u)) { t++; }
    if (t == 0x400u) { return (uint16_t)(sgn | (1u << 10)); }
    return (uint16_t)(sgn | (uint16_t)t);
  }

  e--;
  return (uint16_t)(sgn | (e << 10) | f);
}

uint16_t fp16_neg(uint16_t x) {
  return (uint16_t)(x ^ 0x8000u);
}

uint16_t fp16_add(uint16_t x, uint16_t y) {
  uint16_t sx, sy, ex, ey, fx, fy;
  int ax, ay, er;
  uint32_t mx, my, m, t, g, r, st, l;
  int32_t vx, vy, z;
  uint16_t sz;

  if (n(x)) {
    if ((x & 0x0200u) == 0) { x = (uint16_t)(x | 0x0200u); }
    return x;
  }
  if (n(y)) {
    if ((y & 0x0200u) == 0) { y = (uint16_t)(y | 0x0200u); }
    return y;
  }

  sx = x >> 15;
  sy = y >> 15;
  ex = (x >> 10) & 31u;
  ey = (y >> 10) & 31u;
  fx = x & 0x03ffu;
  fy = y & 0x03ffu;

  if (ex == 31u) {
    if (ey == 31u) {
      if (sx != sy) { return 0x7e00u; }
    }
    return x;
  }
  if (ey == 31u) { return y; }

  if (ex) { ax = (int)ex - 15; } else { ax = -14; }
  if (ey) { ay = (int)ey - 15; } else { ay = -14; }

  if (ex) { mx = (0x400u | fx); } else { mx = fx; }
  if (ey) { my = (0x400u | fy); } else { my = fy; }
  mx <<= 3;
  my <<= 3;

  if (ax > ay) {
    my = s(my, ax - ay);
    er = ax;
  } else {
    mx = s(mx, ay - ax);
    er = ay;
  }

  if (sx) { vx = -(int32_t)mx; } else { vx = (int32_t)mx; }
  if (sy) { vy = -(int32_t)my; } else { vy = (int32_t)my; }
  z = vx + vy;

  if (!z) { return 0; }

  if (z < 0) {
    sz = 1;
    m = (uint32_t)(-z);
  } else {
    sz = 0;
    m = (uint32_t)z;
  }

  if (m >= (1u << 14)) {
    m = s(m, 1);
    er++;
  } else {
    while (m < (1u << 13) && er > -14) {
      m <<= 1;
      er--;
    }
  }

  t = m >> 3;
  g = (m >> 2) & 1u;
  r = (m >> 1) & 1u;
  st = m & 1u;
  l = t & 1u;
  if (g) {
    if (r || st || l) { t++; }
  }

  if (t == 0x800u) {
    t >>= 1;
    er++;
  }

  if (er > 15) { return (uint16_t)((sz << 15) | 0x7c00u); }

  if (er == -14) {
    if (!t) { return 0; }
    if (t >= 0x400u) { return (uint16_t)((sz << 15) | (1u << 10) | ((t - 0x400u) & 0x03ffu)); }
    return (uint16_t)((sz << 15) | (t & 0x03ffu));
  }

  return (uint16_t)((sz << 15) | ((uint16_t)(er + 15) << 10) | (t & 0x03ffu));
}

int fp16_cmp(uint16_t x, uint16_t y) {
  int nx, ny;
  uint16_t sx, sy, ax, ay;

  nx = n(x);
  ny = n(y);
  if (nx || ny) {
    if (nx && ny) { return 0; }
    if (nx) { return 1; }
    return -1;
  }

  if (((x & 0x7fffu) == 0) && ((y & 0x7fffu) == 0)) { return 0; }

  sx = x >> 15;
  sy = y >> 15;
  if (sx != sy) {
    if (sx) { return -1; }
    return 1;
  }

  ax = x & 0x7fffu;
  ay = y & 0x7fffu;
  if (ax == ay) { return 0; }

  if (!sx) {
    if (ax < ay) { return -1; }
    return 1;
  }

  if (ax < ay) { return 1; }
  return -1;
}