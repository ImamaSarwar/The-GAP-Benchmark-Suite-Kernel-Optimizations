CXX      ?= g++
CXXFLAGS ?= -O3 -march=native -std=c++17 -fopenmp -Wall -Wextra

all: bin/pr bin/cc bin/gen_grid

bin/pr: src/pr.cpp src/graph.h src/pr_kernels.h
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ src/pr.cpp

bin/cc: src/cc.cpp src/graph.h src/cc_kernels.h
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ src/cc.cpp

bin/gen_grid: src/gen_grid.cpp
	@mkdir -p bin
	$(CXX) -O2 -o $@ src/gen_grid.cpp

clean:
	rm -rf bin

.PHONY: all clean
