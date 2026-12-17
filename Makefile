# Build with:  make        Run everything with:  make run
CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2 -Iinclude

all: shipments_app validation_runner

shipments_app: src/main.cpp src/csv_loader.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

validation_runner: src/validation.cpp src/csv_loader.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

run: all
	mkdir -p output validation/evidence
	./shipments_app input/practice-data.csv output
	./validation_runner

clean:
	rm -f shipments_app validation_runner
