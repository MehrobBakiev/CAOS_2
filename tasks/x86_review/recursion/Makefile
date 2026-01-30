.PHONY: test clean

CFLAGS += -O0

solution: solution.o main.o

solution.o: solution.S
main.o: main.c

test: solution
	@set -a; [ -f config.env ] && . ./config.env; set +a; python3 ../../../nejudge/test.py --source-file solution.S

clean:
	@rm -f solution solution.o main.o
