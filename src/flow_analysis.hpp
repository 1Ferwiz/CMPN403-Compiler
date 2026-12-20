/*
 * Public contract for control-flow analysis.
 *
 * analyzeFlow runs after semantic analysis on the resolved AST. It reports:
 *   - reads of variables that are not definitely initialized (errors),
 *   - non-void callables that can reach their end without returning (errors),
 *   - variables and parameters that are never read (warnings).
 * It also marks Symbol::used for every symbol read on a reachable path.
 *
 * Definite initialization is computed over the structured control flow
 * (branches, loops, switch fall-through, break/continue/return). Each callable
 * gets a summary of the globals it needs initialized on entry and the globals
 * it initializes on every normal exit; summaries are iterated to a fixed point
 * so calls, recursion and methods carry their global effects to the caller.
 * Facts are keyed by symbol id. Diagnostics are reported in source order.
 */
#ifndef CORELANG_FLOW_ANALYSIS_HPP
#define CORELANG_FLOW_ANALYSIS_HPP

#include "ast.hpp"
#include "diagnostics.hpp"
#include "symbol_table.hpp"

namespace compiler {

void analyzeFlow(Program& program, SymbolTable& table, DiagnosticCollector& diagnostics);

} // namespace compiler

#endif
