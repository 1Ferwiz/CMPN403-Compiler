
# CMPN403 - Compiler Project

A compiler for a custom object-oriented programming language
developed as part of the CMP(N)403 Languages and Compilers
course at Cairo University, Faculty of Engineering.

## Project Overview

The project implements a compiler frontend using Flex and GNU
Bison, supporting procedural and object-oriented programming
constructs.

## Technology Stack

- C++17
- Flex
- GNU Bison
- G++
- GNU Make
- WSL 2 / Ubuntu 24.04 LTS
- Visual Studio Code
- Git and GitHub

## Project Phases

### Phase I

- Language specification
- Lexical analysis
- Syntax analysis
- Lexer and parser testing

### Phase II

- Symbol table
- Semantic analysis
- Syntax error handling
- Intermediate code generation (quadruples)
- Final testing and documentation

## Project Structure

    src/       Compiler source files
    docs/      Language specification and documentation
    tests/     Valid and invalid test programs
    examples/  Example source programs
    build/     Generated files and compiler executable

## Development Environment

The recommended development environment is Ubuntu 24.04 LTS,
running natively or through WSL 2.

Install the required development tools:

    sudo apt update
    sudo apt install build-essential flex bison gdb git



## Build

Generate the lexer and parser, then compile the project:

    make

The compiler executable is generated at `build/compiler`.

## Usage

    ./build/compiler <source-file>

Example:

    ./build/compiler tests/valid/basic.min

## Testing

Run the integration tests:

    make test

Clean and rebuild:

    make clean
    make -j

## Current Implementation

The initial compiler foundation supports a minimal integer
variable declaration to verify the integration between Flex,
Bison and C++17.

The complete language specification, lexer and grammar will
be implemented during Phase I.



## Project Status

Currently under development.
