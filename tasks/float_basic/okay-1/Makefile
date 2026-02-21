.PHONY: test clean

solution: solution.o main.o wrap_x86_64.o

solution.o: solution.S
main.o: main.c
wrap_x86_64.o: ../../common-files/wrap_x86_64.S
	$(CC) -DFUNC=okay -DARGSIZE=20 -c $< -o $@

test: solution
	@set -a; [ -f config.env ] && . ./config.env; set +a; EPS=1e-6 python3 ../../../nejudge/test.py --source-file solution.S --checker cmp-double

clean:
	@rm -f solution solution.o main.o wrap_x86_64.o
