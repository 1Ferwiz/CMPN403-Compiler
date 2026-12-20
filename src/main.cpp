// CoreLang compiler command line driver.
//
// Usage: compiler [--syntax-only] [--json] <source-file>
//
//   --syntax-only  lexical and syntax analysis only
//   --json         print one JSON document on stdout (see report.hpp) instead of
//                  the text report; diagnostics are part of the document
//
// Text mode writes diagnostics to stderr and the symbol table, quadruples and a
// summary to stdout.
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
#include "report.hpp"
#include "semantic.hpp"
#include "symbol_table.hpp"

extern FILE* yyin;

namespace {

struct Options {
    bool syntaxOnly = false;
    bool json = false;
    std::string source;
    bool valid = true;
};

Options parseArguments(int argc, char* argv[])
{
    Options options;
    for (int i = 1; i < argc; ++i)
    {
        const std::string argument = argv[i];
        if (argument == "--syntax-only")
        {
            options.syntaxOnly = true;
        }
        else if (argument == "--json")
        {
            options.json = true;
        }
        else if (argument.rfind("--", 0) == 0 || !options.source.empty())
        {
            options.valid = false;
        }
        else
        {
            options.source = argument;
        }
    }
    if (options.source.empty())
    {
        options.valid = false;
    }
    return options;
}

bool hasInternalError(const compiler::DiagnosticCollector& diagnostics)
{
    for (const auto& diagnostic : diagnostics.all())
    {
        if (diagnostic.phase == compiler::Phase::Internal &&
            diagnostic.severity == compiler::Severity::Error)
        {
            return true;
        }
    }
    return false;
}

} // namespace

int main(int argc, char* argv[])
{
    const Options options = parseArguments(argc, argv);

    if (!options.valid)
    {
        std::cerr << "Usage: "
                  << argv[0]
                  << " [--syntax-only] [--json] <source-file>\n";

        return 1;
    }

    yyin = std::fopen(options.source.c_str(), "r");

    if (yyin == nullptr)
    {
        std::cerr << "Error: Cannot open source file: "
                  << options.source << '\n';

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
        bool analyzed = false;
        bool generated = false;

        if (!options.syntaxOnly && result <= 1)
        {
            // Semantic analysis skips error nodes. Missing statements can
            // change reachability, so flow requires a complete parse.
            compiler::analyzeSemantics(context.program, table, context.diagnostics);
            if (parsed)
            {
                compiler::analyzeFlow(context.program, table, context.diagnostics);
            }
            analyzed = true;
            if (parsed && !context.diagnostics.hasErrors())
            {
                ir = compiler::generateIr(context.program, table, context.diagnostics);
                generated = !context.diagnostics.hasErrors();
            }
        }

        compiler::ReportInput report;
        report.diagnostics = &context.diagnostics;
        report.table = analyzed ? &table : nullptr;
        report.ir = generated ? &ir : nullptr;
        report.syntaxOnly = options.syntaxOnly;
        report.flowAnalyzed = analyzed && parsed;

        if (options.json)
        {
            std::cout << compiler::renderReportJson(report);
        }
        else
        {
            std::cerr << compiler::renderDiagnosticsText(context.diagnostics);
            std::cout << compiler::renderReportText(report);
            if (options.syntaxOnly && context.diagnostics.hasErrors())
            {
                std::cerr << "Parsing failed.\n";
            }
        }

        if (hasInternalError(context.diagnostics) || result > 1)
        {
            return 2;
        }
        return context.diagnostics.hasErrors() || result != 0 ? 1 : 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Internal error: " << error.what() << '\n';
        return 2;
    }
}
