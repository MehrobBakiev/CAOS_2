.PHONY: test clean

solution: solution.o main.o wrap_x86_64.o

solution.o: solution.S
main.o: main.c
wrap_x86_64.o: ../../common-files/wrap_x86_64.S
	$(CC) -DFUNC=ppm_magick -c $< -o $@

test: solution
	@set -a; [ -f config.env ] && . ./config.env; set +a; python3 ../../../nejudge/test.py --source-file solution.S

clean:
	@rm -f solution solution.o main.o wrap_x86_64.o
