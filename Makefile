CXX      ?= g++
CXXFLAGS ?= -O3 -march=native -std=c++17 -Wall -Wextra -DNDEBUG
PY       ?= python3
BIN = build

all: $(BIN)/gen $(BIN)/bench $(BIN)/test_ks $(BIN)/test_bp
$(BIN):
	mkdir -p $(BIN)
$(BIN)/gen: src/gen.cpp src/common.hpp | $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@
$(BIN)/bench: src/bench.cpp src/*.hpp | $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@
# tests are built WITHOUT NDEBUG so asserts are live
$(BIN)/test_ks: tests/test_ks.cpp src/*.hpp | $(BIN)
	$(CXX) -O2 -std=c++17 -Wall -Wextra -Isrc $< -o $@
$(BIN)/test_bp: tests/test_bp.cpp src/*.hpp | $(BIN)
	$(CXX) -O2 -std=c++17 -Wall -Wextra -Isrc $< -o $@

test: $(BIN)/test_ks $(BIN)/test_bp
	./$(BIN)/test_ks && ./$(BIN)/test_bp
instances: $(BIN)/gen
	$(PY) scripts/make_instances.py
tune: all
	$(PY) scripts/tune.py
run: all
	$(PY) scripts/run_experiments.py
analyze:
	$(PY) scripts/analyze.py
# One command regenerates every table and plot in the paper.
reproduce: all test instances tune run analyze
	@echo "Done. Tables: paper/generated/*.tex  Plots: paper/figures/*.pdf"
clean:
	rm -rf $(BIN) data/generated results/*.csv paper/generated paper/figures
