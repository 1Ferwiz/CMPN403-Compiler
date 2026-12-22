# CoreLang Compiler — CMP(N)403

A custom statically typed, procedural and object-oriented language compiler for the Languages and Compilers course at Cairo University, Faculty of Engineering.

The Phase II integration branch includes semantic and flow analysis, a scoped symbol table, quadruples, error recovery, JSON reports and a Tkinter GUI. See the [final report](docs/final_report.md).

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
- [Phase II behavior](#phase-ii-behavior)
- [Troubleshooting](#troubleshooting)

## Start here

New teammates should follow this order:

1. Accept the repository collaboration invitation.
2. Complete the [environment setup](#development-environment-setup).
3. Clone the repository, switch to `dev`, and pull its latest changes.
4. Run `make clean`, `make -j`, and `make test-all` from the repository root in Ubuntu.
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
| Token specification (61 named tokens) | Implemented and verified |
| Complete CFG documentation | Implemented and validated |
| Full Flex scanner | Completed and integrated |
| Full Bison parser | Completed; zero grammar conflicts |
| Line/column tracking and lexical diagnostics | Completed and tested |
| Comprehensive Phase I tests | Completed; 261/261 passed |
| Symbol table, semantic analysis, quadruples | Phase II — implemented and tested |
| Syntax error recovery, JSON report | Phase II — implemented and tested |
| Bonus: constructors, `I2F` conversion, extra semantic checks, Tkinter GUI (`gui/app.py`) | Implemented |

### Work already merged

| Commit | Purpose |
|---|---|
| `a7ff574` | Initial compiler foundation |
| `5a60e87` | Setup/onboarding documentation checkpoint |
| `6380913` | CoreLang language specification, demo and `.core` test extensions |
| `34a863f` | Language-spec merge into dev |
| `b28681c` | Token definitions, complete CFG and do-while language update |
| `569755e` | Grammar-design merge into dev |
| `96f7c9c` | Shared token and location interface |
| `9a6b9a1` | Complete parser and independent tests |
| `80f8436` | Parser merge into dev |
| `1d884af` | Complete Flex lexer |
| `47cf869` | Lexer merge into dev |
| `db4d966` | Integrated lexer/parser checkpoint |

These are historical checkpoint references, not instructions to reset to old commits. Always work from the latest `origin/dev`. The complete lexer and parser are integrated into `dev`. Stable milestones are released to `main` after team review.

## Project scope and decisions

### Course deliverables

| Phase | Target course week | Work |
|---|---|---|
| I | Week 11 | Lex/Flex and Yacc/Bison sources implementing lexical and syntax analysis of the designed language |
| II | Week 14 | Extensible symbol table, semantic checks, quadruple generation, syntax error handling, final testing and documentation |

The final compiler is expected to accept a source file and display corresponding quadruples, syntax errors, semantic errors and the symbol table. The compiler also reports lexical errors and semantic warnings. The final report should describe the project, tools, tokens, quadruple operations and supported class/object syntax, including class-related tokens and quadruples. Consult the instructor's current project document for authoritative grading and submission instructions.

### Language decisions

CoreLang uses `.core` source files, explicit static types and C++-inspired syntax. It is a custom language, not a subset guaranteed to behave like C++.

- Primitive types: `int`, `float`, `bool`, `string`, `char`; `void` only for returns. Class names are object types.
- Variables, constants, arithmetic/relational/logical expressions, assignments, compound assignments, and prefix/postfix updates in expressions, statements and for-loop clauses.
- `if`, `else`, `while`, `repeat-until`, `for`, `switch`, and additional `do-while`; `break`, `continue`, `return`. A conditional body may be a single statement or a block.
- Nested lexical scopes, declaration-before-use, shadowing across scopes, no duplicate declarations in one scope. Global executable statements are allowed; `main()` is not required.
- Classes, primitive attributes, methods, object construction directly through declarations, dot access, and `this` inside methods/constructors. No `new` keyword. All members publicly accessible.
- Constructors: supported bonus, one per class, no overloading; constructor syntax implemented and tested.
- Functions, methods and constructors support trailing default parameters with literal or pure operator expressions. Required arguments come first, and missing arguments use the declared defaults.
- Ordinary variables without initializers remain uninitialized, including globals. Primitive object attributes receive default values (0, 0.0, false, empty string, `'\0'`) unless initialized otherwise.
- Conditions require `bool`. Logical AND/OR short-circuit. Implicit int-to-float conversion is a supported bonus; no implicit narrowing.
- Assignments are statements. Prefix and postfix updates distinguish the new and old value. Switch accepts signed integer literal labels, optional last default, and fall-through.
- Arrays, square brackets, pointers, explicit allocation, inheritance, polymorphism, overloading, object copying and object-valued function parameters/returns are outside the initial scope.

Example of supported Phase I syntax:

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

The three design documents are the implementation contract. If a grammar conflict or inconsistency requires a change, discuss it with the team and update the relevant documents and tests together. The complete CFG has been implemented and validated using GNU Bison with zero grammar conflicts.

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

Bison builds an AST in `src/parser.y`. The driver in `src/main.cpp` runs name and type checks in `src/semantic.cpp`, initialization and reachability checks in `src/flow_analysis.cpp`, then quadruple generation and verification in `src/ir_generator.cpp` and `src/ir.cpp`. The CLI and GUI share `src/report.cpp`. See the [file guide](docs/phase2/HANDOFF.md).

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
| Python 3 | End-to-end testing / optional GUI tools | 3.12.3 |
| VS Code + WSL + C/C++ | Editor and remote development | — |

Exact patch versions are not required. Use C++17-capable G++, Bison 3.8+ and GNU Make 4.3+ (the Makefile uses grouped targets). Python is not required to build the compiler, but Python 3 is required for the end-to-end test suite. WSL was chosen to give the team a consistent Linux toolchain; native Ubuntu users can skip WSL setup. No MSYS2, MinGW, Node.js or extra parser library is required.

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
git fetch origin
git merge --ff-only origin/dev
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
make clean && make -j && make test-all
```

Bison generates the parser and its header. Flex generates
the scanner using that header. G++ compiles the generated
sources and all `src/*.cpp` files into `build/compiler`.

Generated files are kept inside `build/` and ignored by Git.

### Available commands

| Command | Purpose |
|---|---|
| `make` | Build the compiler |
| `make -j` | Parallel build |
| `make clean` | Remove generated files |
| `make test` | Run 2 integration smoke tests |
| `make test-parser` | Run 90 independent parser tests |
| `make test-phase1` | 169 syntax-only CLI cases |
| `make test-phase2` | 9 declaration cases |
| `make test-semantic` | 168 semantic and flow cases |
| `make test-ir` | 27 quadruple cases |
| `make test-integration` | 30 CLI, JSON and headless GUI cases |
| `make test-all` | All 495 tests across seven suites |

### Run the compiler

```bash
./build/compiler examples/demo.core
./build/compiler --json examples/demo.core
./build/compiler --syntax-only examples/demo.core
./build/compiler examples/invalid.core
```

The demo compiles with one unused-variable warning. The invalid example returns 1 and reports two syntax errors and a type mismatch. Exit 0 permits warnings, 1 indicates source or usage errors, and 2 indicates an internal failure.

Run `python3 gui/app.py` with Tkinter and a graphical display for the optional GUI. On Ubuntu the Tkinter package is `python3-tk`.

### Grammar verification

The Makefile enables strict Bison conflict checking:

```text
--warnings=all -Wcounterexamples -Werror=conflicts-sr -Werror=conflicts-rr
```

Generate the automaton report when investigating the grammar:

```bash
mkdir -p build
bison --warnings=all \
    -Wcounterexamples \
    -Werror=conflicts-sr \
    -Werror=conflicts-rr \
    --report=all \
    --report-file=build/parser.output \
    --defines=build/parser.hpp \
    -o build/parser.cpp \
    src/parser.y
```

The expression hierarchy encodes operator precedence and
associativity structurally. Acceptance tests and conflict-free
generation do not formally prove all possible parsing behavior.
Individual expression reduction traces have not yet been tested.

### Syntax-only mode

Use `--syntax-only` to check lexical and syntax rules independently of semantic analysis. The full compiler produces intermediate code and does not execute the program.

## How to continue implementation

### Completed Phase I milestones

| Task | Status |
|---|---|
| Shared lexer/parser token interface | Completed |
| Complete Flex scanner | Completed |
| Complete Bison grammar | Completed |
| Location-aware diagnostics | Completed |
| Lexer/parser integration | Completed |
| Independent parser testing | Completed |
| End-to-end compiler testing | Completed |
| Automated Makefile test targets | Completed |

### Maintaining the implementation contract

The parser owns token declarations. The lexer includes
the generated `parser.hpp` and returns typed token objects.

Preserve the 61-token contract and original lexeme values
for identifiers, integers, floats, strings and characters.

Keep source locations consistent across both components.
Any changes to language syntax must be reflected in the
language specification, token specification, CFG and tests.

Do not suppress grammar conflicts to make a build pass.

### Phase I submission

The explicitly required Phase I deliverables are:

- `src/lexer.l`: Flex lexical analyzer.
- `src/parser.y`: Bison syntax analyzer.

The repository additionally contains the C++ entry point,
Makefile, documentation, demonstration program and automated
tests needed to reproduce and review the implementation.

Follow the instructor's submission instructions for the
required archive format, naming and upload platform.

Generated build files and Git metadata are not part of the
recommended source submission.

### Maintaining Phase II

Keep syntax-only fixtures separate from full compilation tests. Update the [quadruple contract](docs/phase2/IR.md) and expected outputs when changing instructions.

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
git fetch origin
git merge --ff-only origin/dev
git switch -c feature/task-name
git status
```

Replace `task-name` with your real task. If a branch already exists remotely, fetch and switch to that branch rather than recreating it.

Before committing:

```bash
make clean && make -j && make test-all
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
git fetch origin
git merge --ff-only origin/dev
git status
```

Merge stable milestones from `dev` into `main` through a reviewed PR when the team agrees; then synchronize `dev` with `main` if needed. Do not reset or discard teammates' work to make branches match.

## Phase II behavior

The compiler checks scoped names, primitive types, calls, classes, constructors and control flow. Literal Boolean operands determine whether the right side of `&&` or `||` runs. Unknown operands retain both possible paths.

After lexical or syntax errors, completed declarations remain available in a partial symbol table. The compiler skips flow checks on incomplete programs and emits quadruples only on success. See the [verification matrix](docs/phase2/VERIFICATION.md) and [instruction table](docs/final_report.md#3-quadruples).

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
| Build errors after pulling | Run `make clean && make -j && make test-all` |
| VS Code not connected to WSL | Open Ubuntu, go to repository root, run `code .`, verify WSL indicator |
| Source file cannot be opened | Check `pwd`, source path, and `ls tests/valid/` |
| New `.core` file missing from Git status | Run `git check-ignore -v path/to/file.core`; do not reintroduce `*.core` ignore pattern |
| Full demo fails | Verify the latest branch, rebuild and run `make test-all`; inspect the reported source location |
| `git pull --ff-only` fails | Run `git fetch origin` then `git merge --ff-only origin/dev` while on clean `dev`. If fast-forward is impossible, inspect branch history and coordinate before resolving; do not reset blindly |

## Course information

Cairo University — Faculty of Engineering — CMP(N)403 Languages and Compilers. Consult the current course project document for authoritative requirements and submission details. Team assignments are coordinated separately.
