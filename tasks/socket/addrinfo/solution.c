#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>

enum { N = 1001 };

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    char h[N];
    char s[N];

    while (scanf("%1000s%1000s", h, s) == 2) {
        struct addrinfo q = {
            .ai_family = AF_INET,
            .ai_socktype = SOCK_STREAM,
        };
        struct addrinfo *r = NULL;

        int e = getaddrinfo(h, s, &q, &r);
        if (e != 0) {
            printf("%s\n", gai_strerror(e));
            continue;
        }

        const struct sockaddr_in *m = NULL;

        for (struct addrinfo *p = r; p != NULL; p = p->ai_next) {
            const struct sockaddr_in *a = (const struct sockaddr_in *)p->ai_addr;

            if (m == NULL || ntohl(a->sin_addr.s_addr) < ntohl(m->sin_addr.s_addr)) {
                m = a;
            }
        }

        if (m != NULL) {
            printf("%s:%d\n", inet_ntoa(m->sin_addr), ntohs(m->sin_port));
        }

        freeaddrinfo(r);
    }

    return 0;
}