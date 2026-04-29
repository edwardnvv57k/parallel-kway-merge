CXX = g++
CXXFLAGS = -O3 -march=native -std=c++17 -pthread
LDFLAGS = -pthread
TBB_LIBS = -ltbb

# detect TBB
HAS_TBB := $(shell pkg-config --exists tbb && echo yes)
ifneq ($(HAS_TBB),)
    CXXFLAGS += -DHAS_TBB=1
    LDFLAGS += $(TBB_LIBS)
endif

SRC_DIR = src
BUILD_DIR = build
BIN_DIR = bin

# include paths
INCLUDES = -I$(SRC_DIR)/core -I$(SRC_DIR)/algorithms -I$(SRC_DIR)/utils

# find all .cpp files
CORE_SRCS = $(wildcard $(SRC_DIR)/core/*.cpp)
ALGO_SRCS = $(wildcard $(SRC_DIR)/algorithms/*.cpp)
UTIL_SRCS = $(wildcard $(SRC_DIR)/utils/*.cpp)

CORE_OBJS = $(patsubst $(SRC_DIR)/core/%.cpp,$(BUILD_DIR)/core/%.o,$(CORE_SRCS))
ALGO_OBJS = $(patsubst $(SRC_DIR)/algorithms/%.cpp,$(BUILD_DIR)/algorithms/%.o,$(ALGO_SRCS))
UTIL_OBJS = $(patsubst $(SRC_DIR)/utils/%.cpp,$(BUILD_DIR)/utils/%.o,$(UTIL_SRCS))
BENCH_OBJ = $(BUILD_DIR)/benchmark.o
TEST_OBJS = $(patsubst tests/%.cpp,$(BUILD_DIR)/tests/%.o,$(wildcard tests/*.cpp))

ALL_OBJS = $(CORE_OBJS) $(ALGO_OBJS) $(UTIL_OBJS)

.PHONY: all clean check run

all: $(BIN_DIR)/benchmark

$(BIN_DIR)/benchmark: $(ALL_OBJS) $(BENCH_OBJ) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(BIN_DIR)/test_correctness: $(ALL_OBJS) $(BUILD_DIR)/tests/test_correctness.o | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(BIN_DIR)/test_edge: $(ALL_OBJS) $(BUILD_DIR)/tests/test_edge_cases.o | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(BIN_DIR)/test_scaling: $(ALL_OBJS) $(BUILD_DIR)/tests/test_scaling.o | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/core/%.o: $(SRC_DIR)/core/%.cpp | $(BUILD_DIR)/core
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/algorithms/%.o: $(SRC_DIR)/algorithms/%.cpp | $(BUILD_DIR)/algorithms
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/utils/%.o: $(SRC_DIR)/utils/%.cpp | $(BUILD_DIR)/utils
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/benchmark.o: benchmarks/benchmark.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/tests/%.o: tests/%.cpp | $(BUILD_DIR)/tests
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR) $(BUILD_DIR)/core $(BUILD_DIR)/algorithms $(BUILD_DIR)/utils $(BUILD_DIR)/tests $(BIN_DIR):
	mkdir -p $@

check: $(BIN_DIR)/test_correctness $(BIN_DIR)/test_edge $(BIN_DIR)/test_scaling
	@echo "Running correctness tests..."
	$(BIN_DIR)/test_correctness
	@echo "Running edge case tests..."
	$(BIN_DIR)/test_edge
	@echo "Running scaling tests..."
	$(BIN_DIR)/test_scaling

run: $(BIN_DIR)/benchmark
	./$(BIN_DIR)/benchmark --size 100000000 --runs 16 --threads 16

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)