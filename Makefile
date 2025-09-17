all: formula2cnf sat_solver

.PHONY: all clean download test benchmark

%: %.cpp tseitin_encoding.cpp
	g++ -std=c++17 -O3 -g -o $@ $^

download:
	./download.sh

test: download
	./test.sh

benchmark:
	./benchmark.sh

clean:
	rm -f formula2cnf sat_solver
	rm -rf dataset output
