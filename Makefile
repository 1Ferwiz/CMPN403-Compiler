
# Tools
CXX := g++
FLEX := flex
BISON := bison
PYTHON := python3

# Directories
SRC_DIR := src
BUILD_DIR := build

# Compiler flags
CXXFLAGS := -std=c++17 -Wall -Wextra -g
CPPFLAGS := -I$(BUILD_DIR) -I$(SRC_DIR)

# Bison flags
BISONFLAGS := --warnings=all \
              -Wcounterexamples \
              -Werror=conflicts-sr \
              -Werror=conflicts-rr

# Headers every translation unit may depend on
HEADERS := $(wildcard $(SRC_DIR)/*.hpp)

# Output executables
TARGET := $(BUILD_DIR)/compiler
PARSER_TEST_TARGET := $(BUILD_DIR)/parser_tests

# Generated files
PARSER_CPP := $(BUILD_DIR)/parser.cpp
PARSER_HPP := $(BUILD_DIR)/parser.hpp
LEXER_CPP := $(BUILD_DIR)/lexer.cpp

# Phony targets
.PHONY: all clean test test-parser test-phase1 test-phase2 test-all

# Default target
all: $(TARGET)

# Create build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Generate parser and parser header
$(PARSER_CPP) $(PARSER_HPP) &: $(SRC_DIR)/parser.y $(HEADERS) | $(BUILD_DIR)
	$(BISON) $(BISONFLAGS) --defines=$(PARSER_HPP) -o $(PARSER_CPP) $<

# Generate lexer
$(LEXER_CPP): $(SRC_DIR)/lexer.l $(PARSER_HPP) $(HEADERS) | $(BUILD_DIR)
	$(FLEX) -o $@ $<

# Compile compiler executable
$(TARGET): $(SRC_DIR)/main.cpp $(PARSER_CPP) $(PARSER_HPP) $(LEXER_CPP) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SRC_DIR)/main.cpp $(PARSER_CPP) $(LEXER_CPP) -o $@

# Compile independent parser tests
$(PARSER_TEST_TARGET): tests/parser_tests.cpp $(PARSER_CPP) $(PARSER_HPP) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/parser_tests.cpp $(PARSER_CPP) -o $@

# Run integration smoke tests
test: $(TARGET)
	$(TARGET) tests/valid/basic.core
	$(TARGET) tests/invalid/missing_semicolon.core; test $$? -eq 1
	@echo "All integration tests passed."

# Run independent parser tests
test-parser: $(PARSER_TEST_TARGET)
	$(PARSER_TEST_TARGET)

# Run comprehensive Phase I end-to-end tests
test-phase1: $(TARGET)
	$(PYTHON) tests/phase1_tests.py

# Run Phase II declaration regression tests
test-phase2: $(TARGET)
	$(PYTHON) tests/phase2_tests.py $(TARGET)

# Run all available test suites
# test-phase2 joins this list once semantic analysis is merged.
test-all: test test-parser test-phase1
	@echo "All test suites passed successfully."

# Remove generated files
clean:
	rm -rf $(BUILD_DIR)
