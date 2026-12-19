/*
 * CoreLang flow graph and data-flow implementation
 *
 * Build a graph for top-level execution and each callable. Model conditionals,
 * short-circuit expressions, all loops, switch fall-through, break, continue and
 * returns. Record ordered reads and successful writes within a block.
 *
 * Iterate definite initialization using intersection at reachable joins, with
 * initialized parameters at callable entry. Diagnose reachable reads only after
 * convergence. Track any reachable value use for unused warnings and normal exit
 * reachability for missing returns. Compute conservative global read/write
 * summaries across calls and recursive groups. See PLAN.md for the intended rules.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
