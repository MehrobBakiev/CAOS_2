.PHONY: test clean

solution: solution.o

solution.o: solution.S

test: solution
	@set -a; [ -f config.env ] && . ./config.env; set +a; ../../../nejudge/test.py --source-file solution.S

clean:
	@rm -f solution solution.o
