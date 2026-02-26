.PHONY: test clean

CXXFLAGS+=-O2 -Wall -Werror

solution: main.cpp solution.h
	$(CXX) $(CXXFLAGS) main.cpp -o $@

test: solution
	EJUDGE_REAL_TIME_LIMIT_MS=0.300 python3 ../../../nejudge/test.py --checker ignore-spaces --source-file solution.h

clean:
	@rm -f solution
