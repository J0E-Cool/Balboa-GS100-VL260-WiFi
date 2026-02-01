#!/usr/bin/make -f

# Balboa Test Framework Makefile
# Compile and run tests without PlatformIO

CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2
LDFLAGS = 

# Source files
TEST_SRCS = test/test_runner.cpp test/test_frames.cpp test/test_balboa_interface.cpp
TEST_OBJS = $(TEST_SRCS:.cpp=.o)
TEST_BIN = build/test_runner

# Targets
.PHONY: all test clean help

all: test

test: $(TEST_BIN)
	@echo "Running unit tests..."
	@./$(TEST_BIN)

$(TEST_BIN): $(TEST_OBJS)
	@mkdir -p build
	@$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "✓ Built: $@"

%.o: %.cpp
	@$(CXX) $(CXXFLAGS) -c $< -o $@
	@echo "✓ Compiled: $<"

clean:
	@rm -rf build/
	@rm -f $(TEST_OBJS)
	@echo "✓ Cleaned"

help:
	@echo "Balboa Test Framework"
	@echo "====================="
	@echo "Available targets:"
	@echo "  make test    - Compile and run all tests"
	@echo "  make clean   - Remove build artifacts"
	@echo "  make help    - Show this help"
	@echo ""
	@echo "Quick start:"
	@echo "  make test"
