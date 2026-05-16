#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

extern uint64_t measure_min_time(const char *g, int r);
extern bool check_password(const char *g);

int main() {
  setvbuf(stdout, NULL, _IONBF, 0);

  char g[11] = {0};

  check_password(g);

  for (int i = 0; i < 10; ++i) {
    uint64_t m = 0;
    int b = 32;

    for (int c = 32; c < 126; ++c) {
      g[i] = (char)c;
      uint64_t t = measure_min_time(g, 200);

      if (t > m) {
        m = t;
        b = c;
      }
    }

    g[i] = (char)b;
  }

  puts(g);

  return 0;
}