.PHONY: test clean

CFLAGS+=-O2 -Wall -Werror

solution: solution.o

solution.o: solution.c

test: solution solution.c
	EJUDGE_REAL_TIME_LIMIT_MS=0.200 python3 ../../../nejudge/test.py --checker ignore-spaces
	python3 checker.py solution.c

clean:
	@rm -f solution solution.o
