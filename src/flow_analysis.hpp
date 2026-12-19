/*
 * Public contract for control-flow analysis
 *
 * Accept an AST plus resolved semantic identities and append flow diagnostics
 * before the IR pass. Describe basic blocks and typed edges as needed to represent
 * reachable paths. Key data-flow facts by symbol ID, not spelling.
 *
 * Expose enough analysis to verify read-before-initialization, inferred callable
 * global effects, reachable normal exits and unused-variable warnings. Keep
 * temporary flow facts distinct from stable declaration metadata displayed in the
 * symbol report.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
