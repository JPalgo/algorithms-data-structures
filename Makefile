# Build, test and demo targets for the header-only library.
#
#   make test        build and run the unit tests
#   make examples    build the command-line demos into build/bin
#   make smoke       run the demos against the expected outputs in tests/smoke
#   make sanitize    unit tests under AddressSanitizer + UBSan (needs a GCC/Clang with sanitizer runtime)
#   make clean
#
# CXX, CXXSTD and EXTRA_FLAGS can be overridden, e.g. `make CXX=clang++`.

CXX ?= g++
CXXSTD ?= c++20
WARNINGS := -Wall -Wextra -Wpedantic -Werror
CXXFLAGS ?= -O2
ALL_FLAGS := -std=$(CXXSTD) $(WARNINGS) $(CXXFLAGS) $(EXTRA_FLAGS) -Iinclude

BUILD := build
BIN := $(BUILD)/bin
EXE := $(if $(findstring Windows,$(OS)),.exe,)

HEADERS := $(wildcard include/ads/*.hpp include/ads/detail/*.hpp)
TEST_SOURCES := $(wildcard tests/test_*.cpp)
TEST_OBJECTS := $(patsubst tests/%.cpp,$(BUILD)/tests/%.o,$(TEST_SOURCES))
EXAMPLE_NAMES := stack_cli queue_cli list_cli rpn_cli radix_cli graph_cli dict_cli command_generator
EXAMPLE_BINS := $(addprefix $(BIN)/,$(addsuffix $(EXE),$(EXAMPLE_NAMES)))

.PHONY: all test examples smoke sanitize clean

all: test examples

$(BUILD)/tests/%.o: tests/%.cpp $(HEADERS) $(wildcard tests/*.hpp)
	@mkdir -p $(dir $@)
	$(CXX) $(ALL_FLAGS) -c $< -o $@

$(BIN)/ads_tests$(EXE): $(TEST_OBJECTS)
	@mkdir -p $(BIN)
	$(CXX) $(ALL_FLAGS) $^ -o $@

test: $(BIN)/ads_tests$(EXE)
	$(BIN)/ads_tests$(EXE)

$(BIN)/%$(EXE): examples/%.cpp $(HEADERS) $(wildcard examples/*.hpp)
	@mkdir -p $(BIN)
	$(CXX) $(ALL_FLAGS) $< -o $@

examples: $(EXAMPLE_BINS)

smoke: examples
	sh tests/smoke.sh $(BIN) "$(EXE)"

# Sanitizers get their own build directory so that objects are never mixed.
sanitize:
	$(MAKE) BUILD=build-sanitize CXXFLAGS="-O1 -g -fno-omit-frame-pointer" \
	    EXTRA_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all" test

clean:
	rm -rf build build-sanitize
