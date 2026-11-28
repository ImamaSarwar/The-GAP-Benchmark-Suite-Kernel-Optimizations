CXX      ?= g++
CXXFLAGS ?= -O3 -march=native -std=c++17 -fopenmp -Wall -Wextra

all: bin/tc

bin/tc: src/tc.cpp src/graph.h src/tc_kernels.h
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ src/tc.cpp

clean:
	rm -rf bin

.PHONY: all clean
