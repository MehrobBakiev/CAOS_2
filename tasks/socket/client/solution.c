#include <arpa/inet.h>
#include <errno.h>
#include <inttypes.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    if (argc != 4) {
        return 0;
    }

    signal(SIGPIPE, SIG_IGN);

    struct addrinfo h = {
        .ai_family = AF_INET,
        .ai_socktype = SOCK_STREAM,
    };
    struct addrinfo *r = NULL;

    if (getaddrinfo(argv[1], argv[2], &h, &r) != 0) {
        return 0;
    }

    int fd = -1;

    for (struct addrinfo *p = r; p != NULL; p = p->ai_next) {
        fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (fd < 0) {
            continue;
        }

        if (connect(fd, p->ai_addr, p->ai_addrlen) == 0) {
            break;
        }

        close(fd);
        fd = -1;
    }

    freeaddrinfo(r);

    if (fd < 0) {
        return 0;
    }

    FILE *in = fdopen(fd, "r");
    FILE *out = fdopen(dup(fd), "w");

    if (in == NULL || out == NULL) {
        if (in != NULL) {
            fclose(in);
        }
        if (out != NULL) {
            fclose(out);
        }
        return 0;
    }

    if (fprintf(out, "%s\n", argv[3]) < 0 || fflush(out) == EOF) {
        fclose(out);
        fclose(in);
        return 0;
    }

    int k = 0;

    if (fscanf(in, "%d", &k) != 1) {
        fclose(out);
        fclose(in);
        return 0;
    }

    for (int i = 0; i <= k; ++i) {
        if (fprintf(out, "%d\n", i) < 0) {
            fclose(out);
            fclose(in);
            return 0;
        }
    }

    if (fflush(out) == EOF) {
        fclose(out);
        fclose(in);
        return 0;
    }

    uint64_t x = 0;

    if (fscanf(in, "%" SCNu64, &x) != 1) {
        fclose(out);
        fclose(in);
        return 0;
    }

    printf("%" PRIu64 "\n", x);

    fclose(out);
    fclose(in);

    return 0;
}