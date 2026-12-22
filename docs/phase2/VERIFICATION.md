# Phase II coverage and acceptance

The matrix maps course requirements to acceptance evidence. The integration branch includes all seven automated suites. Manual submission checks are listed separately below.

| Assignment item | Work | Evidence required |
|---|---|---|
| Flex lexer and Yacc/Bison parser | Baseline, M1, M5 | Clean build with Bison conflict checks and all existing syntax and location tests passing. Parse the full demo and retain valid and invalid grammar fixtures. |
| Variables, constants, expressions, assignments and blocks | M1, M2, M4 | All declaration shapes and primitive types, precedence, short-circuit case, compound updates, nested shadowing and same-scope collisions. Assert resolved symbol IDs and exact IR for at least one mixed expression. |
| If/else, while, repeat-until, for and switch | M2, M4 | Empty, nested and populated bodies, every taken and skipped edge, optional for clauses, signed cases, default/no default, case fall-through, and nested break/continue. Include existing do-while syntax and its distinct exit polarity. |
| Functions | M2, M4 | Void and value-returning calls, recursion and nested calls, wrong count/type, unknown target, mismatched return and missing reachable return. Check ARG order and function ranges. |
| Extensible scoped symbol table | Baseline, M1, M2, M3, M5 | Display variable, constant, parameter, function, class, field, method and object entries. Include scope parent, type/signature, owner and position. Check shadowed IDs, parameter scopes, locally defined classes and distinct instances. |
| Proper syntax error handling | M5 | Two or more recoverable errors in one file, a lexical error mixed with syntax errors, EOF recovery, nested bracket/block cases, line/column preservation, later valid constructs still recognized and stable exit status. |
| Duplicate declarations and type checking | Baseline, M1, M2, M3 | Collision in one scope, shadowing accepted, both sides of an operand mismatch, wrong initialization/assignment/condition types and repeated class declarations in one scope. |
| Reads before initialization and unused variables | M2 | Straight-line read and write, both branches write vs only one, no-else, loops that run zero or at least once, early return, switch fall-through, short-circuit reads, and call/global effects. Assert that unused global, local and parameter warnings preserve exit status zero. |
| Declared classes and objects | M3, M4 | Unknown class, class used before declaration, out-of-scope class, unknown/non-object receiver, valid instantiation, same class with distinct objects and field defaults. |
| Attributes and methods | M3, M4 | Unknown field/method, calling a field, assigning to a method, valid explicit and implicit receiver access, `this`, field type mismatch, and method calls with valid and invalid argument count and types. |
| Correct quadruples and CLI outputs | M4, M5 | Assert exact representative quadruples, label/region integrity, argument counts and ordering, and all required output sections. A semantic or syntax failure suppresses final executable IR. |
| Source and final report | M7 | Include code and build/run instructions, overview, tools, every token and opcode, class/object syntax, class-related tokens and operations, team contributions and test evidence. Demonstrate from a clean checkout. |
| **Bonus** constructors | M6 | Implicit default, explicit zero- and multi-argument constructors, wrong name/arity/type, duplicate constructor, value return rejection and defaults followed by constructor assignment. |
| **Bonus** conversion quadruples | M6 | Mixed numeric expression, widening assignment/field/argument/return, correct `I2F` placement, unnecessary conversion absent when types match, and float-to-int narrowing rejected. |
| **Bonus** additional semantic checks | M2, M3, M6 | Constant direct/compound/update writes, undeclared names and calls, invalid function return/arguments, misplaced break/continue, duplicate case/member, and invalid `this`. |
| **Bonus** GUI | M6 | Open or type valid and invalid source, compile with the same binary as CLI, show all sections, preserve exit/diagnostic information, and handle missing executable or failed subprocess. Run a Tk display smoke test. |

## Verification

A clean Ubuntu 24.04 WSL build with `make clean` followed by `make -j2 -k test-all` passed 495/495 tests. The [report](../final_report.md#6-reproduction-and-evidence) lists counts by suite. Recovery cases cover retained symbols, malformed signatures and EOF. Flow cases cover skipped and required reads and writes, including prefix and postfix expression updates and compound assignment evaluation order. Character tests cover literals, fields, signatures, comparisons, invalid types and lexical errors. Additional tests cover nearest-if else binding, single-statement loop jumps, required/optional argument counts, default type validation, recursive calls, method and constructor defaults and ordered ARG slots. Live GUI checks also passed, including the uninitialized explicit argument in discussion test6.

Before submission, repeat the demo and GUI check on the presentation machine, confirm team credits, record the submitted revision and exclude generated files from the package.
