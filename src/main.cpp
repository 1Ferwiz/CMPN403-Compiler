
#include <cstdio>
#include <iostream>
#include <string>

#include "parser.hpp"

extern FILE* yyin;

int main(int argc, char* argv[])
{
    const bool syntaxOnly = argc == 3 && std::string(argv[1]) == "--syntax-only";
    const int sourceIndex = syntaxOnly ? 2 : 1;

    if (argc != sourceIndex + 1)
    {
        std::cerr << "Usage: "
                  << argv[0]
                  << " [--syntax-only] <source-file>\n";

        return 1;
    }

    yyin = std::fopen(argv[sourceIndex], "r");

    if (yyin == nullptr)
    {
        std::cerr << "Error: Cannot open source file: "
                  << argv[sourceIndex] << '\n';

        return 1;
    }

    compiler::ParseContext context;
    compiler::Parser parser(context);

    const int result = parser.parse();

    std::fclose(yyin);

    if (result == 0 && !syntaxOnly && !context.semanticErrors.empty())
    {
        for (const auto& error : context.semanticErrors)
        {
            std::cerr << error << '\n';
        }

        return 1;
    }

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
