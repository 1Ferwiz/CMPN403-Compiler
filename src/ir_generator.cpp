/*
 * AST-to-quadruple lowering
 *
 * Generate expressions, conversions, assignment and compound updates. Emit branches
 * for short-circuit logic, if/else, every loop, switch fall-through, break and
 * continue. Emit callable regions and parameters, contiguous ARG groups, calls
 * and returns. Emit class layouts, object creation, field loads/stores, methods
 * and constructors with the documented receiver convention.
 *
 * Follow docs/phase2/IR.md for evaluation order, preserving argument values across
 * side effects, evaluating a target once, and region-specific labels. All operands
 * refer to resolved identities from semantic analysis.
 *
 * Architecture scaffold. See docs/phase2/HANDOFF.md for integration order.
 */
