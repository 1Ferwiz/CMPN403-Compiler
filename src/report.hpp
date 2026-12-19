/*
 * Compiler reporting interface
 *
 * Accept the final diagnostic collection, symbol and scope records, and optional
 * valid IR. Provide text and JSON rendering that consume the same data. Define
 * the result status and versioned JSON schema described in the handoff.
 *
 * The CLI selects the output mode. Keep stdout/stderr behavior explicit and
 * permit deterministic report ordering for regression tests and the GUI.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
