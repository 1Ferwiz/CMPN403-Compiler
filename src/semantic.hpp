/*
 * Public contract for CoreLang semantic analysis
 *
 * Accept the AST and a compilation diagnostic collector. Return an owned semantic
 * model containing persistent scopes and symbols plus per-node resolved types,
 * symbol identities, callable/member targets, receiver and lvalue facts, and
 * int-to-float conversion sites. Document the lifetime of IDs and source spans.
 *
 * Represent bindings for variables, constants, parameters, functions, classes,
 * fields, methods, constructors and objects. Expose enough information for
 * flow_analysis and ir_generator without exposing parser state or relying on
 * name resolution in downstream passes.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
