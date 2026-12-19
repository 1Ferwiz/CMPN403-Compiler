/*
 * Compilation diagnostics and source locations
 *
 * Define a one-based source position and a half-open span that all passes can use.
 * Define lexical, syntax, semantic and internal diagnostic phases, severities,
 * stable codes, readable messages and an optional source span.
 *
 * Own a collector per compilation. Support ordered diagnostics, severity counts
 * and an error query. Keep existing lexical and syntax wording during migration.
 * Suppress follow-on diagnostics at damaged nodes in the responsible pass.
 * Render text and JSON through report.cpp so both interfaces share the same data.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
