#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <immintrin.h>
#include <sys/random.h>

// наш пароль
static int inited = 0;
static char SECRET[16] = "SECRET_STRING";

// функция доступна студентам извне
bool check_password(const char *guess) {
    const int PWDLEN = 10;
    if (inited == 0) {
        const int MINCHAR = 32;
        const int MAXCHAR = 126;
        getrandom(SECRET, PWDLEN, 0);
        SECRET[PWDLEN] = '\0';
        for (int i = 0; i != PWDLEN; ++i) {
            SECRET[i] = MINCHAR + ((unsigned)SECRET[i]) % (MAXCHAR - MINCHAR);
        }
        printf("%s\n", SECRET);
        inited = 1;
    }
    for (int i = 0; i < PWDLEN; i++) {
        if (guess[i] != SECRET[i]) {
            return false;
        }

        // код в любом случае выполняется крайне быстро, так замедляем
        for (volatile int delay = 0; delay < 50; delay++) {
            _mm_pause();
        }
    }

    return true;
}
