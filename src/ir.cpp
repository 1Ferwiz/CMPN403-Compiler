/*
 * Quadruple representation utilities
 *
 * Implement opcode names, deterministic operand formatting and structural checks.
 * Check label uniqueness and region-local jumps, contiguous argument slots,
 * resolved receiver/member identities and compatible operand kinds. Distinguish
 * quoted strings from symbolic names and render missing operands consistently.
 *
 * Keep AST traversal in ir_generator.cpp and output-section construction in
 * report.cpp. Both report modes should observe the same IR and identities.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
