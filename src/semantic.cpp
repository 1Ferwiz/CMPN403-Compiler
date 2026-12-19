/*
 * Resolve CoreLang names and types through the semantic.hpp contract
 *
 * Migrate duplicate declaration handling out of parser actions as each AST path is
 * implemented. Use stable scoped symbols and source-order declaration visibility.
 * Check reads, writes, operators, conditions, constants, function signatures and
 * calls, returns, class registration, object declarations, fields, method calls,
 * receivers and this. Match arguments and record optional widening explicitly.
 *
 * Register callable headers before their bodies and class member signatures before
 * method bodies. Bind parameters and outermost body declarations in one scope.
 * Use an error type to limit cascades. Record valid reads/writes and resolved
 * control targets for flow analysis. Delegate path-sensitive initialization and
 * return coverage to flow_analysis.cpp. See docs/phase2/PLAN.md for edge cases.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
