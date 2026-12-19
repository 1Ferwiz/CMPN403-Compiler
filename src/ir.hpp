/*
 * CoreLang intermediate representation contract
 *
 * Define the opcode enum, typed operands, four-field Quad and ProgramIR with
 * class layouts, top-level execution and independent callable regions. Attach
 * source spans where useful. Represent literals, symbol/member IDs, labels,
 * temporaries and missing operands distinctly.
 *
 * Declare formatter and structural verifier interfaces. Keep this representation
 * independent of the AST, Bison and terminal formatting. See docs/phase2/IR.md for
 * opcode meanings, argument slots and region conventions.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
