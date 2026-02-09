.PHONY: test clean

CFLAGS+=-O2 -Wall -Werror

solution: solution.o main.o

solution.o: solution.c
main.o: main.c

test: solution
	@set -a; [ -f config.env ] && . ./config.env; set +a; python3 ../../../nejudge/test.py --source-file solution.c

clean:
	@rm -f solution solution.o main.o
