CXX      ?= g++
CXXFLAGS ?= -O3 -march=native -std=c++17 -fopenmp -Wall -Wextra

bin/pr: src/pr.cpp src/graph.h src/pr_kernels.h
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ src/pr.cpp

clean:
	rm -rf bin

.PHONY: clean
