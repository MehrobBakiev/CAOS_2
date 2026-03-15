#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/random.h>

// наш пароль
static int inited = 0;
static char SECRET[16] = "SECRET_STRING";
static const int SECRET_LEN = 9;

// функция доступна студентам извне
bool check_password(const char *guess) {
    if (inited == 0) {
        const int PWDLEN = 10;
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
    if (strlen(guess) != SECRET_LEN) {
        return false;
    }
    for (int i = 0; i < SECRET_LEN; i++) {
        if (guess[i] != SECRET[i]) {
            return false;
        }

        // код в любом случае выполняется крайне быстро, так замедляем
        for (volatile int delay = 0; delay < 1000000; delay++)
            ;
    }

    return true;
}
