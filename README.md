# CoreLang Compiler — CMP(N)403

A custom statically typed, procedural and object-oriented language compiler for the Languages and Compilers course at Cairo University, Faculty of Engineering.

**Current checkpoint:** December 1, 2026 — language specification, token specification and CFG documented and merged into `dev`. Full lexer/parser implementation is next. The existing executable is only a working integration foundation, not a complete compiler.

Repository: [1Ferwiz/CMPN403-Compiler](https://github.com/1Ferwiz/CMPN403-Compiler) (private).

## Contents

- [Start here](#start-here)
- [Project scope and decisions](#project-scope-and-decisions)
- [Documentation](#documentation)
- [Architecture and repository structure](#architecture-and-repository-structure)
- [Development environment setup](#development-environment-setup)
- [Build and test](#build-and-test)
- [How to continue implementation](#how-to-continue-implementation)
- [Git workflow](#git-workflow)
- [Phase II roadmap](#phase-ii-roadmap)
- [Troubleshooting](#troubleshooting)

## Start here

New teammates should follow this order:

1. Accept the repository collaboration invitation.
2. Complete the [environment setup](#development-environment-setup).
3. Clone the repository, switch to `dev`, and pull its latest changes.
4. Run `make clean`, `make -j`, and `make test` from the repository root in Ubuntu.
5. Read `docs/language_spec.md`, `docs/tokens.md`, and `docs/grammar.md` in that order.
6. Read the existing `src/main.cpp`, `src/lexer.l`, `src/parser.y`, and `Makefile`.
7. Coordinate task ownership with the team and create a feature branch from `dev`.
8. Follow the [implementation roadmap](#how-to-continue-implementation). Do not redesign the agreed language independently.

### Current status

| Milestone | Status |
|---|---|
| Toolchain selection, WSL setup, GitHub repository | Completed |
| Initial Flex/Bison/C++17 integration | Completed and smoke-tested |
| University requirements and previous project reference analysis | Completed |
| CoreLang language design and `.core` extension | Completed |
| Language specification | Completed and merged |
| Token specification (59 named tokens) | Completed and merged |
| Complete CFG documentation | Completed and merged; Bison validation pending |
| Full Flex scanner | Pending |
| Full Bison parser | Pending |
| Line/column tracking and lexical diagnostics | Pending |
| Comprehensive Phase I tests | Pending |
| Symbol table, semantic analysis, quadruples | Phase II — pending |
| Optional semantic features and GUI | Pending / scope dependent |

### Work already merged

| Commit | Purpose |
|---|---|
| `a7ff574` | Initial compiler foundation |
| `5a60e87` | Setup/onboarding documentation checkpoint |
| `6380913` | CoreLang language specification, demo and `.core` test extensions |
| `34a863f` | Language-spec merge into dev |
| `b28681c` | Token definitions, complete CFG and do-while language update |
| `569755e` | Grammar-design merge into dev |

These are historical checkpoint references, not instructions to reset to old commits. Always work from the latest `origin/dev`. At this checkpoint `dev` contains the design work; `main` remains the stable foundation.

## Project scope and decisions

### Course deliverables

| Phase | Target course week | Work |
|---|---|---|
| I | Week 11 | Lex/Flex and Yacc/Bison sources implementing lexical and syntax analysis of the designed language |
| II | Week 14 | Extensible symbol table, semantic checks, quadruple generation, syntax error handling, final testing and documentation |

The final compiler is expected to accept a source file and display corresponding quadruples, syntax errors, semantic errors and the symbol table. Lexical diagnostics and semantic warnings are also planned. The final report should describe the project, tools, tokens, quadruple operations and supported class/object syntax, including class-related tokens and quadruples. Consult the instructor's current project document for authoritative grading and submission instructions.

### Language decisions

CoreLang uses `.core` source files, explicit static types and C++-inspired syntax. It is a custom language, not a subset guaranteed to behave like C++.

- Primitive types: `int`, `float`, `bool`, `string`; `void` only for returns. Class names are object types.
- Variables, constants, arithmetic/relational/logical expressions, assignments, compound assignments, standalone prefix/postfix updates.
- `if`, `else`, `while`, `repeat-until`, `for`, `switch`, and additional `do-while`; `break`, `continue`, `return`.
- Nested lexical scopes, declaration-before-use, shadowing across scopes, no duplicate declarations in one scope. Global executable statements are allowed; `main()` is not required.
- Classes, primitive attributes, methods, object construction directly through declarations, dot access, and `this` inside methods/constructors. No `new` keyword. All members publicly accessible.
- Constructors: planned bonus, one per class, no overloading; constructor syntax already documented.
- Ordinary variables without initializers remain uninitialized, including globals. Primitive object attributes receive default values (0, 0.0, false, empty string) unless initialized otherwise.
- Conditions require `bool`. Logical AND/OR short-circuit. Implicit int-to-float conversion is a planned bonus; no implicit narrowing.
- Assignments and increment/decrement are not general expressions. Switch accepts signed integer literal labels, optional last default, and fall-through.
- Arrays, square brackets, pointers, explicit allocation, inheritance, polymorphism, overloading, object copying and object-valued function parameters/returns are outside the initial scope.

Example of the target language (not yet accepted by the current executable):

```cpp
class Student {
    int grade;

    Student(int grade) {
        this.grade = grade;
    }

    int getGrade() {
        return this.grade;
    }
};

Student s(90);
int result = s.getGrade();
```

## Documentation

| File | What it defines | Read before |
|---|---|---|
| [Language specification](docs/language_spec.md) | Language syntax, behavior, scope, type rules, OOP and semantic requirements | Any implementation task |
| [Token specification](docs/tokens.md) | Token names, regex patterns, values, comments, locations, errors | Lexer and parser work |
| [Context-free grammar](docs/grammar.md) | Formal productions, precedence, statements, classes and parser guidelines | Parser work and syntax tests |
| [Demo program](examples/demo.core) | Representative target program containing classes, constructors, expressions and control flow | Integration testing |

The three design documents are the implementation contract. If a grammar conflict or inconsistency requires a change, discuss it with the team and update the relevant documents and tests together. The CFG has not yet been validated by generating the actual complete Bison parser.

The previous year's project was studied as a reference for procedural syntax and compiler organization. We chose C++17 rather than its C implementation, and added the class/object features required this year. Do not assume the previous implementation supports OOP or every token it defines. No previous-year source archive is required to build this repository; follow course rules on reuse and attribution.

## Architecture and repository structure

```text
.core source file
      |
      v
Flex scanner (src/lexer.l) -- typed tokens + locations --> Bison parser (src/parser.y)
                                                              |
                                       Phase II: semantic actions / analysis
                                                              |
                                    symbol table, diagnostics, quadruples
```

`src/main.cpp` opens the input file, assigns Flex's `yyin`, constructs `compiler::Parser`, invokes `parse()`, closes the file and returns the parser result. The scanner returns `compiler::Parser::symbol_type` through `yylex()` using generated token constructors. Bison uses `lalr1.cc`, namespace `compiler`, parser class `Parser`, variant semantic values, detailed syntax errors and full LAC. Locations are planned but not implemented yet.

The planned approach is modular syntax-directed translation using Bison semantic actions and separate semantic/symbol/IR helpers in Phase II. No AST, executable machine code generator or external runtime is required by the current plan. Revisit architecture if testing demonstrates a genuine need.

```text
CMPN403-Compiler/
├── .gitattributes
├── .gitignore
├── README.md
├── Makefile
├── src/
│   ├── lexer.l
│   ├── parser.y
│   └── main.cpp
├── docs/
│   ├── language_spec.md
│   ├── tokens.md
│   └── grammar.md
├── examples/
│   └── demo.core
├── tests/
│   ├── valid/
│   │   └── basic.core
│   └── invalid/
│       └── missing_semicolon.core
└── build/                 # generated locally; ignored by Git
```

Placeholder `.gitkeep` files may also be present. Never edit generated `build/lexer.cpp`, `build/parser.cpp`, or `build/parser.hpp` directly. Make regenerates them from the source definitions. `.core` files are source files and must remain trackable; the old crash-dump ignore pattern `*.core` was removed deliberately.

### Technology stack

| Technology | Purpose | Tested foundation version |
|---|---|---|
| WSL 2 / Ubuntu | Linux development on Windows | Ubuntu 24.04.4 LTS |
| G++ / GCC | C++17 compiler | 13.3.0 |
| Flex | Scanner generator | 2.6.4 |
| GNU Bison | Parser generator | 3.8.2 |
| GNU Make | Build automation | 4.3 |
| GDB | Debugging | 15.1 |
| Git | Version control | 2.43.0 |
| Python 3 | Optional testing / GUI tools | 3.12.3 |
| VS Code + WSL + C/C++ | Editor and remote development | — |

Exact patch versions are not required. Use C++17-capable G++, Bison 3.8+ and GNU Make 4.3+ (the Makefile uses grouped targets). Python is not required by the current build. WSL was chosen to give the team a consistent Linux toolchain; native Ubuntu users can skip WSL setup. No MSYS2, MinGW, Node.js or extra parser library is required.

## Development environment setup

### 1. Repository access

Accept the GitHub collaboration invitation using your own GitHub account. Open the [private repository](https://github.com/1Ferwiz/CMPN403-Compiler) to verify access. Contact the repository owner if you cannot access it.

### 2. Install WSL 2 and Ubuntu (Windows users)

In Windows PowerShell:

```powershell
wsl --status
wsl --list --verbose
```

If Ubuntu is already installed under WSL 2, skip installation. Otherwise open PowerShell as Administrator:

```powershell
wsl --install -d Ubuntu-24.04
```

Restart Windows if requested. Open Ubuntu from the Start menu and set your own Linux username and password. Verify:

```powershell
wsl --version
wsl --list --verbose
```

If Ubuntu uses WSL 1, convert it using the exact distro name listed:

```powershell
wsl --set-version Ubuntu-24.04 2
```

If the distribution name differs, substitute it. [Official WSL installation guide](https://learn.microsoft.com/en-us/windows/wsl/install).

### 3. Install VS Code and WSL extension

Install [Visual Studio Code](https://code.visualstudio.com/) on Windows. From Windows PowerShell (or the Extensions panel):

```powershell
code --install-extension ms-vscode-remote.remote-wsl
```

Do not install a separate Linux VS Code GUI inside WSL. Native Ubuntu users can install VS Code normally and do not need the WSL extension.

### 4. Install dependencies inside Ubuntu

Open Ubuntu (or `wsl -d Ubuntu-24.04` using the actual distro name). All following Bash commands run inside Ubuntu, not PowerShell.

```bash
sudo apt update
sudo apt install -y build-essential flex bison gdb git python3 openssh-client
```

Verify:

```bash
cat /etc/os-release
g++ --version
gcc --version
flex --version
bison --version
make --version
gdb --version
git --version
python3 --version
```

### 5. Configure Git identity

Use your own name and GitHub-associated email (or GitHub-provided noreply email):

```bash
git config --global user.name "Your Full Name"
git config --global user.email "your-email@example.com"
git config --global user.name
git config --global user.email
```

### 6. Set up GitHub SSH authentication

Check for existing keys and test authentication:

```bash
ls -la ~/.ssh
ssh -T git@github.com
```

If it already authenticates as the correct GitHub account, skip key generation. Otherwise, generate a key only if you do not have a suitable existing one:

```bash
ssh-keygen -t ed25519 -C "$(git config --global user.email)"
```

Accept the default path if it is unused. Never overwrite an existing key unintentionally. A passphrase is recommended.

```bash
eval "$(ssh-agent -s)"
ssh-add ~/.ssh/id_ed25519
cat ~/.ssh/id_ed25519.pub
```

On WSL, you can optionally copy the public key with `clip.exe < ~/.ssh/id_ed25519.pub`.

Open [GitHub SSH settings](https://github.com/settings/keys), select **New SSH key**, choose Authentication Key, paste the public key and save. Only share the `.pub` file, never the private key.

```bash
ssh -T git@github.com
```

If prompted about GitHub's host key, compare the fingerprint with [GitHub's official fingerprints](https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/githubs-ssh-key-fingerprints) before accepting. Successful authentication reports `Hi USERNAME! You've successfully authenticated, but GitHub does not provide shell access.` The shell-access message and exit status 1 are normal for this authentication test. Confirm that USERNAME is your account.

### 7. Clone and switch to dev

Inside Ubuntu, keep the repository in the Linux filesystem rather than `/mnt/c/`:

```bash
mkdir -p ~/projects
cd ~/projects
git clone git@github.com:1Ferwiz/CMPN403-Compiler.git
cd CMPN403-Compiler
git switch dev
git pull --ff-only origin dev
pwd
git remote -v
git status
```

If already cloned, do not clone again; navigate to your existing repository, ensure your work is committed or safely stashed, then update `dev`.

### 8. Open VS Code in WSL

```bash
code .
```

The first launch installs the VS Code server inside Ubuntu. Confirm the bottom-left indicator says `WSL: Ubuntu` (the distro name may vary). Open the integrated terminal using Ctrl + backtick. Install Microsoft C/C++ into the WSL environment through the Extensions panel (Install in WSL), or run in the connected terminal:

```bash
code --install-extension ms-vscode.cpptools
```

[VS Code WSL documentation](https://code.visualstudio.com/docs/remote/wsl).

## Build and test

Run from the repository root in Ubuntu:

```bash
make clean
make -j
make test
```

`make` also works for a non-parallel incremental build. Bison first generates the parser and header, Flex generates the scanner using that header, and G++ compiles these with `src/main.cpp`. Output is `build/compiler`. `make clean` removes the generated build directory. Additional Bison-generated headers may be present.

Run the current valid example:

```bash
./build/compiler tests/valid/basic.core
echo $?
```

Expected at the foundation checkpoint:

```text
Variable declaration: x
Parsing successful.
0
```

Run the invalid smoke test:

```bash
./build/compiler tests/invalid/missing_semicolon.core
echo $?
```

Expected:

```text
Parser: syntax error, unexpected end of file, expecting ;
Parsing failed.
1
```

`make test` runs both and verifies the invalid case returns 1. The final message should be `All integration tests passed.` The intentional syntax error is expected. Exact diagnostic wording may change once the full parser is implemented.

**Important:** the current parser accepts exactly one declaration shaped like `int x;`. The full demo is a target program, not a passing test at this checkpoint:

```bash
./build/compiler examples/demo.core
```

This is expected to fail until the complete lexer and parser are implemented. Do not treat the current two passing smoke tests as proof of complete Phase I support.

The current command-line interface takes exactly one input filename. File-open or argument errors return 1; otherwise the program returns Bison's parser result (normally 0 for success, 1 for parse failure, 2 for memory exhaustion).

## How to continue implementation

### Recommended task order

The next milestone is full Phase I implementation. Assign owners as a team; the following roles and branch names are suggestions, not assigned responsibilities.

| Order | Task | Main files | Completion condition |
|---|---|---|---|
| 1 | Shared token and location interface | `src/parser.y`, `src/lexer.l`, `src/main.cpp` if needed | Consistent token constructors and signatures; clean baseline build |
| 2 | Complete lexer | `src/lexer.l` | All documented tokens, comments, locations and lexical failures |
| 3 | Complete grammar | `src/parser.y` | All documented productions; zero Bison conflicts |
| 4 | Diagnostics and integration | shared source files | Clear error locations; nonzero exit for invalid input |
| 5 | Comprehensive tests | `tests/`, `examples/`, `Makefile` | Full valid/invalid syntax coverage and demo accepted |
| 6 | Phase I review | documentation and source | Clean build from fresh clone; team review and submission preparation |

### A. Shared lexer/parser contract — coordinate first

The Bison parser owns token declarations. Flex depends on its generated `parser.hpp`; the lexer and parser cannot independently choose token names or constructor signatures.

1. Add the 59 documented named token definitions to `parser.y` (23 keywords, 4 identifiers/literals, 23 operators, 7 delimiters, 2 scanner-control tokens). Boolean values are keyword tokens. Bison may also have internal symbols not counted here.
2. Rename the current `INT` token to `INT_TYPE` consistently in both files. Preserve `END` as token number 0.
3. Use `std::string` values for `IDENTIFIER`, `INT_LITERAL`, `FLOAT_LITERAL`, `STRING_LITERAL`; other documented tokens carry no extra semantic value.
4. Enable Bison `%locations` and coordinate the lexer location argument and the parser error callback signature. Update all token-constructor calls together. Preserve a working minimal grammar until the full rules land.
5. Build and test the shared interface before separate lexer and parser branches diverge.

Suggested first PR: `feature/token-interface`. After merging it, lexer and parser owners can branch from the same `dev` checkpoint. Alternatively, use one integration branch if the team prefers to avoid overlapping edits. Do not start separate conflicting changes to the shared interface.

### B. Lexer owner

Suggested branch: `feature/lexer`.

Read `docs/tokens.md` in full. Implement all keyword, identifier, literal, operator and delimiter rules. Use longest-match behavior and put keywords before identifiers; handle multi-character operators, strings and comments correctly. Use a Flex start condition for multiline comments. Track one-based line/column locations across tokens, whitespace and comments (including EOF and error locations). Reject unsupported characters, invalid escapes, unterminated strings and comments. Never silently skip invalid input. Report the lexical error and propagate failure. Preserve original literal spelling for future semantic conversion.

A lexer-only token trace/test driver may be useful for checking the complete scanner before the full grammar is merged; coordinate it with the team. The minimal parser cannot validate every scanner token on its own.

### C. Parser owner

Suggested branch: `feature/parser`.

Read `docs/grammar.md` in full. Translate productions into Bison rules; use `%empty` for epsilon and retain the start symbol `program`. Cover global items, declarations, functions, classes, constructors, references, calls, all control flow, nested blocks and expression precedence. Use the documented grammar levels for precedence and associativity. Class names remain `IDENTIFIER`; class existence is a semantic issue, not a lexer issue. Keep Phase I primarily syntactic; do not introduce Phase II symbol-table side effects prematurely.

Enable strict conflict checks in the Bison build rule (planned Makefile enhancement, not present yet):

```text
--warnings=all -Wcounterexamples -Werror=conflicts-sr -Werror=conflicts-rr
```

Resolve conflicts instead of suppressing them with `%expect`. An actual complete Bison generation with zero shift/reduce and reduce/reduce conflicts is a required internal milestone. If changes are needed, synchronize the CFG document and tests.

### D. Testing owner and integration

Suggested branch: `feature/phase1-tests`.

Prepare separate focused `.core` fixtures for valid and invalid syntax. Add them to automated testing when their corresponding implementation is available. Include at least:

| Area | Examples to test |
|---|---|
| Lexing | All tokens, keyword/identifier distinction, longest match, strings/escapes, multiline comments, EOF, invalid characters |
| Declarations | Initialized/uninitialized variables, multiple declarators, constants, invalid missing expressions |
| Expressions | Precedence, unary signs, nested calls, parentheses, rejection of chained assignment / updates inside expressions |
| Control flow | If/else-if, while, do-while, repeat-until, for with optional clauses, switch cases/default, nested blocks |
| Functions | Typed parameters, calls, recursion syntax, returns; reject prototypes and nested ordinary functions |
| OOP | Classes, attributes, methods, direct object declaration, constructors, `this`, dot access; reject missing class semicolon and unsupported member chains |
| Diagnostics | Missing punctuation, unexpected token/EOF, lexical errors, line and column accuracy |
| Integration | Full `examples/demo.core` and a focused do-while case |

Separate syntax-invalid inputs from semantic-invalid inputs. For example:

```cpp
int x;
int y = x;
```

This is valid syntax and must be accepted by a complete Phase I parser, but Phase II must detect uninitialized use. Similarly, `UnknownClass obj;` is syntactically valid and semantically invalid. `int x = ;` is syntactically invalid. Do not expect semantic checking before Phase II. Later consider separate semantic test directories or metadata.

### Phase I definition of done

- All required language syntax plus documented extra do-while and constructor syntax implemented.
- Lexer/parser token contract matches documentation; line/column diagnostics work.
- Clean `make clean && make -j && make test` succeeds using the team toolchain.
- Bison reports no unresolved grammar conflicts; no rules are silently disabled.
- Valid syntax fixtures and demo parse successfully; invalid fixtures fail with useful diagnostics and nonzero exit.
- Documentation matches implemented behavior. Review source files and tests via pull requests; prepare Lex/Yacc source deliverables according to the course instructions.

## Git workflow

| Branch | Purpose |
|---|---|
| `main` | Stable tested milestones / release checkpoints |
| `dev` | Integration branch, latest team work |
| `feature/*` | Individual implementation tasks |
| `fix/*`, `docs/*` | Fixes and documentation tasks |

Do not develop directly on `main` or `dev`. Agree file ownership before editing shared source. Start each new task from latest `dev`:

```bash
git switch dev
git pull --ff-only origin dev
git switch -c feature/task-name
git status
```

Replace `task-name` with your real task. If a branch already exists remotely, fetch and switch to that branch rather than recreating it.

Before committing:

```bash
make clean
make -j
make test
git status
git diff
git diff --check
# Stage only your intended files, for example:
git add src/lexer.l
git diff --cached --check
git diff --cached --stat
git commit -m "feat: implement scanner rules"
git push -u origin feature/task-name
```

Use meaningful prefixes (`feat:`, `fix:`, `docs:`, `test:`, `refactor:`, `chore:`). Adjust the staged files, message and branch to your task. Open a GitHub pull request with **base `dev`**, compare your feature branch. Include summary, tests and any known limitations. Request team review before merging; the previous documentation PRs used merge commits. Never force-push shared branches.

To incorporate changes while on your feature branch with a clean working tree:

```bash
git fetch origin
git merge origin/dev
```

Resolve conflicts collaboratively, rebuild, test and push. If unsure about a conflict, ask the owner rather than overwriting their changes. After your PR is merged:

```bash
git switch dev
git pull --ff-only origin dev
git status
```

Merge stable milestones from `dev` into `main` through a reviewed PR when the team agrees; then synchronize `dev` with `main` if needed. Do not reset or discard teammates' work to make branches match.

## Phase II roadmap

Begin after the Phase I syntax baseline is stable. Design interfaces collaboratively before implementation; filenames and exact quadruple operations are not finalized.

- Extensible symbol table: variables, constants, parameters, functions, classes, attributes, methods, objects; nested scope tracking and appropriate name resolution. Prefer C++ standard containers rather than arbitrary fixed-size arrays.
- Semantic analysis: duplicate declarations, type misuse, reads before initialization, unused-variable detection, duplicate classes in one scope, undeclared classes/objects, undeclared attributes/methods, attribute assignment compatibility, method argument count/types. Report unused variables as warnings per language design. Handle control-flow initialization conservatively; a single linear initialization flag is not sufficient for all branches.
- Additional planned checks: constant modification, undeclared variables/functions, return and call validation, break/continue context, switch duplicates, duplicate class members, `this` and constructor validation.
- Quadruples: `(operator, argument1, argument2, result)` for expressions, assignments, jumps, calls/returns, class/object operations, attributes, methods and constructors. Coordinate labels, temporaries, backpatching, short-circuit behavior and loop/switch control flow. The final instruction set is not yet defined.
- Bonuses: constructor semantics, optional int-to-float conversion quadruples, additional checks and possibly GUI after mandatory work is stable. Do not assume any optional feature guarantees bonus marks.
- Final report, complete tests, final outputs and review against the course specification.

Example of illustrative future quadruples for `int x = 5 + 2 * 3;` (not current output or a finalized instruction set):

```text
(MUL, 2, 3, t1)
(ADD, 5, t1, t2)
(ASSIGN, t2, _, x)
```

## Development guidelines

Use C++17 and modular code; keep grammar productions readable. Avoid unnecessary dependencies and broad unrelated refactors. Coordinate shared interfaces and document changes. Add valid/invalid tests for every new feature. Do not commit generated files, binaries, credentials, private SSH keys or editor-specific local settings. Keep `.core` fixtures tracked. Preserve course-required functionality and distinguish mandatory work from bonuses.

## Troubleshooting

| Problem | What to do |
|---|---|
| `flex` or `bison` not found | Inside Ubuntu: `sudo apt update` then `sudo apt install -y flex bison` |
| Bison version too old / Make grouped targets fail | Check `bison --version` and `make --version`; use the recommended Ubuntu toolchain |
| `Permission denied (publickey)` | Verify SSH account/key, run `eval "$(ssh-agent -s)"`, `ssh-add ~/.ssh/id_ed25519`, `ssh -T git@github.com` |
| Repository not found | Accept invitation; verify correct GitHub account and remote URL |
| Makefile missing separator | Recipe lines must begin with a real TAB, not spaces |
| `parser.hpp` missing | Build using `make` from root; do not compile lexer manually before Bison generates its header |
| Token constructor / `make_...` errors | Check lexer token names and values against parser declarations; coordinate `%locations` signatures; clean rebuild |
| Build errors after pulling | Run `make clean && make -j && make test` |
| VS Code not connected to WSL | Open Ubuntu, go to repository root, run `code .`, verify WSL indicator |
| Source file cannot be opened | Check `pwd`, source path, and `ls tests/valid/` |
| New `.core` file missing from Git status | Run `git check-ignore -v path/to/file.core`; do not reintroduce `*.core` ignore pattern |
| Full demo fails at initial checkpoint | Expected until the full grammar and scanner are integrated |
| `git pull --ff-only` fails | Local branch diverged; inspect `git status` and `git log --oneline --graph --all`; coordinate before resolving, do not reset blindly |

## Course information

Cairo University — Faculty of Engineering — CMP(N)403 Languages and Compilers. Consult the current course project document for authoritative requirements and submission details. Team assignments are coordinated separately.
