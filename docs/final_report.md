# CMP(N)403 CoreLang final report outline

Replace each item below with the final implementation and evidence. Record the submitted commit and team members before exporting the document. Use the course's submission format and deadlines.

## Project overview and tools

Explain CoreLang, input source files and outputs. Include the team roles and versions of Flex, Bison, C++17 compiler, Make, Python and optional Tk. Explain AST, scoped lookup, diagnostics and intermediate representation in the team's implementation.

## Complete token catalog

Use [the token reference](tokens.md) and compare it with Flex and Bison. List each token, spelling or pattern, meaning and one example where useful. Include class, receiver, dot operator, literals and every delimiter and operator. Explain the handling of ignored input and unexpected characters.

## Quadruples

For every emitted opcode, list its argument and result meanings and a small example. Use [the proposed IR contract](phase2/IR.md) as the starting point and reconcile it with emitted output. Include expression precedence, short-circuit flow, branches, loops, switch, calls and returns. Document scope-qualified symbol identities, temporaries and labels.

## Classes and objects

Show class declarations, attributes and defaults, methods, object instantiation, explicit and implicit member access, and multiple independent instances. Include a table mapping relevant tokens and syntax to class/object quadruples. Describe constructor syntax and conversion quadruples if implemented, and show actual examples.

## Symbol table, diagnostics and semantics

Explain scope structure, stable IDs, shadowing, declarations, class layout, callable signatures, flow checks and unused warnings. Show valid outputs, error locations and multiple diagnostics. Include explicit required and bonus behaviors demonstrated by the submitted compiler.

## Reproduction and evidence

Record setup, the exact build/test commands, actual test counts, and the submitted commit SHA. Show at least one valid program with symbols and quadruples and one invalid program with syntax and semantic diagnostics. If a GUI is delivered, include how to launch it plus a screenshot and its verified output. Resolve every row of [the verification matrix](phase2/VERIFICATION.md) before submission.
