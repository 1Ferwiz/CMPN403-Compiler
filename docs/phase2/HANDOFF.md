# CoreLang implementation handoff

Use `dev` as the shared integration branch. The working compiler includes the Phase II declaration checkpoint at `1ad2f1d`. Architecture files describe the remaining work in place. The build currently uses the original compiler sources and baseline test suites.

Read [the implementation order](PLAN.md), [the quadruple contract](IR.md), and [the course coverage matrix](VERIFICATION.md). Use [the report outline](../final_report.md) to collect real evidence during implementation.

## End-to-end compiler

```mermaid
flowchart TD
    Source["CoreLang source file"] --> Lexer["Flex tokens and spans"]
    Lexer --> Parser["Bison AST and recovery"]
    Parser --> Semantic["Name and type analysis"]
    Semantic --> Flow["Flow and initialization"]
    Semantic --> Symbols["Scoped symbol records"]
    Flow --> IR["Quadruple generation"]
    Lexer --> Diagnostics["Diagnostics"]
    Parser --> Diagnostics
    Semantic --> Diagnostics
    Flow --> Diagnostics
    Symbols --> Report["Text or JSON report"]
    IR --> Report
    Diagnostics --> Report
    Report --> CLI["Compiler CLI"]
    Report --> GUI["Optional GUI"]
```

The CLI opens a source file and owns a compilation session. The lexer and parser produce an owned AST with source spans and diagnostics. Semantic analysis builds the symbol table and attaches resolved types, references and conversion sites to AST nodes. The flow pass checks initialization and use information against the resolved program. The IR pass consumes valid resolved input. The report combines the results, and the optional GUI runs the same binary through its JSON output.

### Shared contracts and ownership

- **Source spans.** Use one-based line and column and half-open ranges. Convert Bison locations to a compiler-owned span at the parser boundary. Preserve the existing behavior for comments, CRLF, tabs and EOF.
- **Syntax.** The AST owns its children with values or unique ownership. Attributes, parameters, nested bodies, cases and argument lists preserve source order. Stable node IDs key semantic facts. Explicit error nodes or absent optional slots represent recovered or omitted syntax.
- **Symbols and types.** Keep persisted scopes and stable symbol IDs. A symbol carries kind, name, scope, declaration span, a type or callable signature and an optional owner. A scope has an ID and parent. A class has member indexes and field defaults. Represent class types by resolved symbol ID. Keep an error type for recovery and void only where the language allows it. Display declaration metadata independently of a flow-specific initialization result.
- **Semantic result.** Per-node data includes resolved symbol/member/callable ID, result type, lvalue kind, receiver identity where applicable, explicit conversion sites and control-flow targets. The flow and IR passes use these identities without repeating name lookup. Scope retention and symbol report ordering do not depend on hash iteration order.
- **Pass boundaries.** Syntax-only mode exercises scanning and parsing. A full run checks semantics and flow, then generates IR if there are zero errors. After recovery, analyze only reliable subtrees and mark incomplete output clearly. One compilation owns its own state, with no mutable state shared between compilation sessions.
- **CLI and JSON.** Preserve `build/compiler source.core` and `--syntax-only`. For the GUI add `--json`, document accepted flag combinations and validate missing filenames. Exit 0 for success with or without warnings, 1 for invalid source or ordinary input/CLI failures, and 2 for an internal or resource failure. Text diagnostics retain stderr and existing location wording where tests depend on it. JSON uses one stdout document with `schemaVersion`, `status`, `diagnostics`, `scopes`, `symbols`, and `quadruples`. For a compilation diagnostic include `phase`, `severity`, `code`, `message` and `span`. Quadruples include their region and the four fields. Partial results use an explicit status with valid arrays. The GUI also handles failures that produce no JSON.

## Repository file guide

### Existing project files

| Path | What belongs here and why |
|---|---|
| [`README.md`](../../README.md) | Project setup, build/run commands, status and navigation to the implementation handoff. |
| [`Makefile`](../../Makefile) | Flex/Bison generation, C++ compilation and automated suite targets. Add source and header dependencies as passes become live. Keep generated artifacts under `build/`. |
| [`src/lexer.l`](../../src/lexer.l) | Flex rules, token values, source positions and lexical diagnostics. Route diagnostics to the session during the migration. |
| [`src/parser.y`](../../src/parser.y) | Bison grammar, AST construction and recovery boundaries. Move the current declaration actions into semantics only when corresponding AST traversal is in place. |
| [`src/main.cpp`](../../src/main.cpp) | CLI argument handling, source input, pass ordering and reporting. Extend with JSON when the report module is ready. |
| [`src/symbol_table.hpp`](../../src/symbol_table.hpp) | Current nested scope and variable binding implementation. Grow it to stable IDs, callable signatures, class/member indexes and reportable scope records. Use shared semantic types consistently across passes. |
| [`docs/language_spec.md`](../language_spec.md), [`docs/grammar.md`](../grammar.md), [`docs/tokens.md`](../tokens.md) | CoreLang behavior, grammar and token catalog. Preserve their contracts and update any approved clarification when the implementation lands. |
| [`examples/demo.core`](../../examples/demo.core) | Integrated language demo. Ensure final demo remains valid in full semantic mode and showcases objects, methods and supported bonuses. |
| [`tests/parser_tests.cpp`](../../tests/parser_tests.cpp) | Existing token-stream parser suite. Use it to preserve grammar behavior during AST changes. |
| [`tests/phase1_tests.py`](../../tests/phase1_tests.py) | Existing lexer/parser CLI tests in syntax-only mode. Preserve location, diagnostic and CLI checks. |
| [`tests/phase2_tests.py`](../../tests/phase2_tests.py) | Existing nine declaration acceptance cases. Keep them active and extend them if declaration-specific edge cases are found. |
| [`tests/valid/basic.core`](../../tests/valid/basic.core), [`tests/invalid/missing_semicolon.core`](../../tests/invalid/missing_semicolon.core) | Make smoke-test inputs for valid parsing and a syntax failure. |
| `.gitignore`, `.gitattributes` and existing `.gitkeep` files | Project housekeeping. The markers retain fixture directories and generated output stays ignored. |

### Architecture scaffolds

| Path | What to implement and why |
|---|---|
| [`src/ast.hpp`](../../src/ast.hpp) | Owned, location-aware representation of all supported CoreLang constructs. Gives semantics and IR explicit program structure. |
| [`src/diagnostics.hpp`](../../src/diagnostics.hpp) | Shared source spans, diagnostic codes, phases, severities and a session collector. Gives each pass a consistent reporting API. |
| [`src/semantic.hpp`](../../src/semantic.hpp) and [`src/semantic.cpp`](../../src/semantic.cpp) | Declare the analysis contract in the header and implement declaration, reference, type, function and class checks in the source file. Supply resolved facts for later passes. |
| [`src/flow_analysis.hpp`](../../src/flow_analysis.hpp) and [`src/flow_analysis.cpp`](../../src/flow_analysis.cpp) | Define and implement flow analysis for reachability, initialization, variable use and global callable effects. Makes branch and loop checks dependable. |
| [`src/ir.hpp`](../../src/ir.hpp) and [`src/ir.cpp`](../../src/ir.cpp) | Typed quad operands, opcodes, regions, class metadata and validation/formatting. Gives the generator, reports and tests the same representation. |
| [`src/ir_generator.hpp`](../../src/ir_generator.hpp) and [`src/ir_generator.cpp`](../../src/ir_generator.cpp) | Declare and implement AST-to-quad lowering. Resolve labels, evaluation order and receiver conventions according to the IR contract. |
| [`src/report.hpp`](../../src/report.hpp) and [`src/report.cpp`](../../src/report.cpp) | Text and JSON renderer for diagnostics, symbols and quads. Gives evaluator and GUI a consistent view of one compilation result. |
| [`gui/app.py`](../../gui/app.py) | Optional Tkinter front end calling the CLI with `--json`. Its docstring contains interaction and error-handling requirements. |
| [`tests/phase2_integration.py`](../../tests/phase2_integration.py) | Future end-to-end assertions for semantic checks, file/CLI/report behavior, exact quad fixtures and bonuses. Its docstring specifies the test structure and Make integration. |
| [`docs/phase2/PLAN.md`](PLAN.md), [`IR.md`](IR.md), [`VERIFICATION.md`](VERIFICATION.md), [`HANDOFF.md`](HANDOFF.md) | Implementation order, IR instruction contract, requirement-to-evidence matrix and system/file guide. |
| [`docs/final_report.md`](../final_report.md) | Submission report template. Replace checklist text with verified implementation details and examples. |

## Suggested four-person split

Assign one teammate to each area. The owner makes edits to the shared files in that row and coordinates changes requested by the other three. The proposed roles are unassigned so the team can choose who takes each part.

| Person | Area and file ownership | Deliverable |
|---|---|---|
| **1** | Front end. Own `src/lexer.l`, `src/parser.y`, `src/ast.hpp`, `src/diagnostics.hpp`, and syntax/lexer tests in `tests/parser_tests.cpp` and `tests/phase1_tests.py`. | Build source-spanned AST nodes for the full language, preserve syntax behavior and add recovery. Coordinate the transfer of parser-side declaration checks with Person 2 and the CLI transition with Person 4. |
| **2** | Semantics. Own `src/symbol_table.hpp`, `src/semantic.*`, `src/flow_analysis.*`, and declaration coverage in `tests/phase2_tests.py`. | Deliver scoped IDs, name/type checking, functions, classes, objects, initialization, unused warnings, and constructor/conversion semantics. Publish the resolved semantic model needed by Person 3. |
| **3** | Quadruples. Own `src/ir.*`, `src/ir_generator.*`, and `docs/phase2/IR.md`. | Deliver typed instructions, lowering, control flow, calls, object operations, constructor invocation, conversion emission and IR checks. Supply exact expected quads for the relevant acceptance fixtures. |
| **4** | Integration and delivery. Own `Makefile`, `src/main.cpp`, `src/report.*`, `tests/phase2_integration.py`, `gui/`, project docs other than the IR contract, and integrated demo files in `examples/`. | Wire the passes, finish CLI and GUI output, integrate the test runner, maintain the final report and validate end-to-end acceptance. Other owners supply tests and evidence for their modules. |

For work that spans areas, use one small integration PR with the relevant owners. In particular, Person 1 and Person 2 coordinate when a Bison action moves into semantics so it runs once. Person 4 makes the corresponding build and CLI edits. Person 2 and Person 3 agree on symbol, type and conversion fields before lowering depends on them.

### How to merge the work

1. Agree on the shared contracts first. Person 1 owns AST and diagnostic interfaces, Person 2 owns semantic facts and symbol IDs, Person 3 owns the quad format, and Person 4 owns the report schema and build integration. Merge interface edits before dependent feature changes.
2. Create one short-lived feature branch per task from current `dev`. Target `dev` in every PR. Keep PRs small and update them from `origin/dev` after a dependency merges. Ask the file owner to review any PR that touches their path.
3. Merge one vertical slice first. The parser produces AST nodes for a scoped declaration, variable read and assignment. The semantic pass resolves them, the CLI reports errors, and the test runner verifies the result. Then expand syntax and semantics while the IR owner works against agreed contracts and fixtures.
4. Give shared-file edits to that file's owner. Person 4 coordinates changes to `Makefile`, the CLI and the integration runner. Each person can add independent fixtures under a dedicated `tests/fixtures/phase2/` subdirectory for syntax, semantics, IR or integration.
5. Pull the newest `dev` into the feature branch before merging, run `make clean && make -j && make test-all`, and include new acceptance evidence. If edits overlap, have the file owner resolve them with the author who depends on the change.

## Start from dev

Run this from a clean worktree. Replace the example branch name with the task you are taking.

```bash
git switch dev
git pull --ff-only origin dev
make clean && make -j && make test-all
git switch -c feature/phase2-your-task
```

While working on your feature branch, use `git fetch origin` and `git merge origin/dev` to incorporate changes already merged by teammates. Keep the previous Phase I and Phase II suites passing as each slice lands. Before submission, follow the full acceptance matrix and run the demo from a fresh checkout.
