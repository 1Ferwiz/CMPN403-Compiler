
#include <cstdio>
#include <iostream>

#include "parser.hpp"

extern FILE* yyin;

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: "
                  << argv[0]
                  << " <source-file>\n";

        return 1;
    }

    yyin = std::fopen(argv[1], "r");

    if (yyin == nullptr)
    {
        std::cerr << "Error: Cannot open source file: "
                  << argv[1] << '\n';

        return 1;
    }

    compiler::Parser parser;

    const int result = parser.parse();

    std::fclose(yyin);

    if (result == 0)
    {
        std::cout << "Parsing successful.\n";
    }
    else
    {
        std::cerr << "Parsing failed.\n";
    }

    return result;
}
