CXX ?= g++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra -Iinclude

CORE = src/parser.cpp src/stats.cpp src/anomaly.cpp src/analyzer.cpp src/report.cpp

all: systrace systrace_naive systrace_tests

systrace: src/main.cpp $(CORE)
	$(CXX) $(CXXFLAGS) $^ -o $@

systrace_naive: tools/naive_main.cpp $(CORE)
	$(CXX) $(CXXFLAGS) $^ -o $@

systrace_tests: tests/test_main.cpp $(CORE)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: systrace_tests
	./systrace_tests

clean:
	rm -f systrace systrace_naive systrace_tests

.PHONY: all test clean
