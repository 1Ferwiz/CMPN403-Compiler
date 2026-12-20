/*
 * Lowering of a valid CoreLang program into quadruples.
 *
 * Precondition: the program passed lexical, syntax, semantic and flow
 * analysis without errors, so every reference is resolved and typed. No name
 * resolution or type inference happens here; the generator reads the symbol
 * ids, types, receivers and widening sites that semantic analysis left on the
 * AST. Temporaries and labels are numbered deterministically per region.
 * An internal inconsistency (a verifier failure) is reported as an Internal
 * diagnostic rather than producing unchecked IR.
 */
#ifndef CORELANG_IR_GENERATOR_HPP
#define CORELANG_IR_GENERATOR_HPP

#include "ast.hpp"
#include "diagnostics.hpp"
#include "ir.hpp"
#include "symbol_table.hpp"

namespace compiler {

ProgramIR generateIr(Program& program, const SymbolTable& table,
                     DiagnosticCollector& diagnostics);

} // namespace compiler

#endif
