
# Tools
CXX := g++
FLEX := flex
BISON := bison

# Directories
SRC_DIR := src
BUILD_DIR := build

# Compiler flags
CXXFLAGS := -std=c++17 -Wall -Wextra -g
CPPFLAGS := -I$(BUILD_DIR)

# Output executable
TARGET := $(BUILD_DIR)/compiler

# Generated files
PARSER_CPP := $(BUILD_DIR)/parser.cpp
PARSER_HPP := $(BUILD_DIR)/parser.hpp
LEXER_CPP := $(BUILD_DIR)/lexer.cpp

# Default target
.PHONY: all clean test

all: $(TARGET)

# Create build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Generate parser and parser header
$(PARSER_CPP) $(PARSER_HPP) &: $(SRC_DIR)/parser.y | $(BUILD_DIR)
	$(BISON) --warnings=all --defines=$(PARSER_HPP) -o $(PARSER_CPP) $<

# Generate lexer
$(LEXER_CPP): $(SRC_DIR)/lexer.l $(PARSER_HPP) | $(BUILD_DIR)
	$(FLEX) -o $@ $<

# Compile compiler executable
$(TARGET): $(SRC_DIR)/main.cpp $(PARSER_CPP) $(PARSER_HPP) $(LEXER_CPP)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SRC_DIR)/main.cpp $(PARSER_CPP) $(LEXER_CPP) -o $@

# Run integration tests
test: $(TARGET)
	$(TARGET) tests/valid/basic.core
	$(TARGET) tests/invalid/missing_semicolon.core; test $$? -eq 1
	@echo "All integration tests passed."
# Remove generated files
clean:
	rm -rf $(BUILD_DIR)
