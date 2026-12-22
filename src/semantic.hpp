/*
 * Public contract for CoreLang semantic analysis.
 *
 * analyzeSemantics walks the AST once, builds the scoped symbol table and
 * annotates the nodes in place:
 *   - Reference::symbol / memberSymbol / implicitMember: resolved targets
 *   - Expr::type and Reference::type: resolved types (Type::Error after a
 *     reported problem, which suppresses follow-on diagnostics)
 *   - Expr::widen: an int value that must be converted to float at this node
 *   - Stmt::symbol / scope / objectSymbol / ctorSymbol, Declarator::symbol,
 *     Param::symbol, FieldDecl::symbol, SwitchCase::value
 * Symbol and scope ids stay valid for the lifetime of the SymbolTable.
 *
 * Flow-sensitive checks (initialization, reachability, unused variables) are
 * done afterwards by analyzeFlow in flow_analysis.hpp.
 */
#ifndef CORELANG_SEMANTIC_HPP
#define CORELANG_SEMANTIC_HPP

#include "ast.hpp"
#include "diagnostics.hpp"
#include "symbol_table.hpp"

namespace compiler {

void analyzeSemantics(Program& program, SymbolTable& table,
                      DiagnosticCollector& diagnostics);

} // namespace compiler

#endif
