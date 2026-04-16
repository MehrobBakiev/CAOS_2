#include <stdint.h>

static int f(const unsigned char *s) {
  return s[0] == 0xF0 && s[1] == 0x9F && s[2] == 0xA6 && s[3] == 0x8D;
}

int gcount(const char *s, int n) {
  static const char *p;
  static int m;
  static int a;

  if (p && s == p + 1 && n == m - 1) {
    if (m >= 4 && f((const unsigned char *)p)) {
      --a;
    }
    p = s;
    m = n;
    return a;
  }

  const unsigned char *x = (const unsigned char *)s;
  int c = 0;

  for (int i = 0; i + 3 < n; ++i) {
    c += f(x + i);
  }

  p = s;
  m = n;
  a = c;
  return c;
}