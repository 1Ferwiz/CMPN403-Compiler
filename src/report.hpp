/*
 * Compiler reporting: text and JSON views of one compilation.
 *
 * Both renderers consume the same ReportInput, so the command-line report, the
 * JSON used by the GUI and the tests always describe the same result.
 *
 * Text mode: diagnostics go to stderr (renderDiagnosticsText); the symbol table,
 * quadruples and a one-line summary go to stdout (renderReportText).
 * JSON mode (--json): one document on stdout, schemaVersion 1:
 *   {
 *     "schemaVersion": 1,
 *     "status": "ok" | "failed",       // failed = at least one error
 *     "mode": "compile" | "syntax-only",
 *     "complete": true | false,        // true when every pass ran (quadruples valid)
 *     "summary": {"errors": n, "warnings": n},
 *     "diagnostics": [{"phase","severity","code","message",
 *                      "span": {"begin": {"line","column"}, "end": {...}}}],
 *     "scopes":  [{"id","parent","kind","label","symbols":[ids]}],
 *     "symbols": [{"id","name","displayName","kind","type","scope","owner",
 *                  "line","column","initialized","used", ...}],
 *     "quadruples": [{"region","regionKind","op","arg1","arg2","result","line","column"}]
 *   }
 * Arrays are always present and valid; scopes, symbols and quadruples are empty
 * when the pass that produces them did not run. Empty operands are "_".
 * Diagnostics are in the order they were reported.
 */
#ifndef CORELANG_REPORT_HPP
#define CORELANG_REPORT_HPP

#include <string>

#include "diagnostics.hpp"
#include "ir.hpp"
#include "symbol_table.hpp"

namespace compiler {

struct ReportInput {
    const DiagnosticCollector* diagnostics = nullptr;
    const SymbolTable* table = nullptr;  // set when semantic analysis ran
    const ProgramIR* ir = nullptr;       // set when quadruples were generated
    bool syntaxOnly = false;
    bool flowAnalyzed = false;  // JSON used is null when usage is unknown
};

std::string renderDiagnosticsText(const DiagnosticCollector& diagnostics);
std::string renderReportText(const ReportInput& input);
std::string renderReportJson(const ReportInput& input);

} // namespace compiler

#endif
