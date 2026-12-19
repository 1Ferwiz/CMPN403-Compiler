# Phase II coverage and acceptance

Map of the CMP(N)403 Project Document pp. 1–3 to the design and its acceptance evidence. An item is complete when its implementation is integrated and its listed evidence passes. Architecture files alone satisfy the handoff, while implementation and acceptance remain future milestones.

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

## Command gates

1. Start in the project root on Ubuntu or WSL with Make, Flex, Bison 3.8+, G++ with C++17, and Python 3. Run `make clean && make -j && make test-all`. The architecture baseline uses 2 smoke, 80 parser, 130 Phase I end-to-end and 9 declaration cases.
2. Extend `make test-all` when `tests/phase2_integration.py` has executable cases. Keep syntax-only acceptance separate from semantic checks. Validate both stdout and stderr and exit status from real CLI calls.
3. Run a valid class demo and an invalid source with independent errors. Inspect semantic warnings, symbols, and a known quadruple sequence. After structured output is implemented, check that JSON and human-readable output describe the same result.
4. For the final submission, follow [the report outline](../final_report.md), record actual commands and results, and confirm the package excludes generated build files. Verify a clean checkout reproduces those results. Have another teammate repeat the demo and GUI smoke test.

The scope chart covers the requirements and bonuses specified in the course PDF. Implementation evidence and grading follow the acceptance gates above.
