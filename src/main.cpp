// CoreLang compiler command line driver.
//
// Usage: compiler [--syntax-only] <source-file>
//
// Exit status: 0 success (warnings allowed), 1 invalid source or command line,
// 2 internal failure.

#include <cstdio>
#include <exception>
#include <iostream>
#include <string>

#include "diagnostics.hpp"
#include "flow_analysis.hpp"
#include "ir.hpp"
#include "ir_generator.hpp"
#include "parser.hpp"
#include "semantic.hpp"
#include "symbol_table.hpp"

extern FILE* yyin;

namespace {

void printDiagnostics(const compiler::DiagnosticCollector& diagnostics)
{
    for (const auto& diagnostic : diagnostics.all()) {
        std::cerr << compiler::DiagnosticCollector::format(diagnostic) << '\n';
    }
}

} // namespace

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

    try
    {
        compiler::ParseContext context;
        compiler::setLexerDiagnostics(&context.diagnostics);
        compiler::Parser parser(context);

        const int result = parser.parse();

        std::fclose(yyin);
        compiler::setLexerDiagnostics(nullptr);

        const bool parsed = result == 0 && !context.diagnostics.hasErrors();
        compiler::SymbolTable table;
        compiler::ProgramIR ir;

        if (parsed && !syntaxOnly)
        {
            // Later passes only run on a program that parsed cleanly, so
            // recovered syntax errors cannot cause misleading name errors.
            compiler::analyzeSemantics(context.program, table, context.diagnostics);
            compiler::analyzeFlow(context.program, table, context.diagnostics);
            if (!context.diagnostics.hasErrors())
            {
                ir = compiler::generateIr(context.program, table, context.diagnostics);
            }
        }

        printDiagnostics(context.diagnostics);

        if (parsed && !context.diagnostics.hasErrors())
        {
            if (syntaxOnly)
            {
                std::cout << "Parsing successful.\n";
            }
            else
            {
                std::cout << "Semantic analysis successful.\n\nQuadruples:\n"
                          << compiler::formatProgram(ir);
            }
            return 0;
        }

        std::cerr << (parsed ? "Semantic analysis failed.\n" : "Parsing failed.\n");
        return result > 1 ? 2 : 1;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Internal error: " << error.what() << '\n';
        return 2;
    }
}
