#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  if (argc != 2) {
    return 0;
  }

  signal(SIGPIPE, SIG_IGN);

  int s = socket(AF_INET, SOCK_STREAM, 0);
  if (s < 0) {
    return 0;
  }

  int o = 1;
  setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &o, sizeof(o));

  struct sockaddr_in a;
  memset(&a, 0, sizeof(a));
  a.sin_family = AF_INET;
  a.sin_addr.s_addr = htonl(INADDR_ANY);
  a.sin_port = htons(strtol(argv[1], NULL, 10));

  if (bind(s, (struct sockaddr *)&a, sizeof(a)) < 0) {
    close(s);
    return 0;
  }

  if (listen(s, 16) < 0) {
    close(s);
    return 0;
  }

  int32_t z = 0;

  while (1) {
    int c = accept(s, NULL, NULL);
    if (c < 0) {
      continue;
    }

    uint32_t u = 0;
    char *p = (char *)&u;
    size_t n = 0;

    while (n < sizeof(u)) {
      ssize_t r = read(c, p + n, sizeof(u) - n);
      if (r <= 0) {
        break;
      }
      n += r;
    }

    close(c);

    if (n != sizeof(u)) {
      continue;
    }

    u = ntohl(u);

    int32_t x;
    memcpy(&x, &u, sizeof(x));

    z += x;

    if (x == 0) {
      break;
    }
  }

  printf("%d\n", z);

  close(s);
  return 0;
}