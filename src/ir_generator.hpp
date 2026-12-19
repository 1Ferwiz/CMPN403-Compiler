/*
 * Contract for lowering a valid CoreLang program into quadruples
 *
 * Consume the AST and resolved semantic model after flow validation. Return
 * ProgramIR from ir.hpp using deterministic temporaries, labels, source spans and
 * symbol IDs. Document an error-free input precondition and expose any internal
 * lowering failure through the diagnostic mechanism.
 *
 * No further name resolution or type inference is necessary here. The semantic
 * model supplies the selected symbols, receiver, conversions and control targets.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
