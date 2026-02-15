.PHONY: test clean

CFLAGS+=-O3 -march=native -Wall -Werror

solution: solution.o main.o

solution.o: solution.c
main.o: main.c

test: solution
	@set -a; [ -f config.env ] && . ./config.env; set +a; EJUDGE_REAL_TIME_LIMIT_MS=1.5 python3 ../../../nejudge/test.py --source-file solution.c

clean:
	@rm -f solution solution.o main.o
