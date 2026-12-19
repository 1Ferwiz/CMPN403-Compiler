/*
 * CoreLang abstract syntax tree
 *
 * Input is Bison reductions and their source locations. Output is an owned Program
 * with stable node identities used by semantic analysis and IR generation.
 *
 * Implement source spans and literal, name, unary, binary, call and member
 * expressions. Model ordinary, constant and object declarations, assignments and
 * updates, blocks, every supported branch and loop, switch cases, break, continue,
 * returns, functions, classes, fields, methods and constructors. Represent omitted
 * clauses explicitly and retain child lists in source order.
 *
 * Use compiler-owned spans from diagnostics.hpp. Keep Bison-generated types,
 * symbol lookup, type checking and quadruple emission outside the AST. Define
 * recovery nodes so later passes can skip unreliable parts of a program safely.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
