/*
 * Render compiler results for humans and the GUI
 *
 * Emit the diagnostics, scoped symbol table and final quadruples requested in
 * the evaluation. Include scope parent and symbol owners, types/signatures and
 * locations. Keep warnings distinguishable from errors and show readable partial
 * results after recoverable failures.
 *
 * Implement one JSON document in structured mode, with escaped strings and no
 * human text mixed into stdout. Preserve readable lexical and syntax diagnostics
 * in text mode. Verify both modes represent the same compilation result.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
