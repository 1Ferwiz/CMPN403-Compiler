
# CMPN403 - Compiler Project

A compiler for a custom object-oriented programming language,
developed as part of the CMP(N)403 Languages and Compilers course
at Cairo University, Faculty of Engineering.

## Project Overview

The project implements a compiler frontend using Flex and GNU
Bison with C++17, supporting both procedural and object-oriented
programming constructs.

The compiler will perform lexical analysis, syntax analysis,
semantic analysis, symbol table management, and intermediate
code generation using quadruples.

## CoreLang

CoreLang is our custom statically typed programming language
supporting procedural and object-oriented programming.

Source files use the `.core` extension.

The language specification is available in
[docs/language_spec.md](docs/language_spec.md).
## Technology Stack

| Technology | Purpose |
|---|---|
| C++17 | Compiler implementation |
| Flex | Lexical analyzer generator |
| GNU Bison | Syntax analyzer generator |
| G++ | C++ compiler |
| GNU Make | Build automation |
| GDB | Debugging |
| WSL 2 / Ubuntu 24.04 LTS | Development environment |
| Visual Studio Code | Code editor |
| Git and GitHub | Version control and collaboration |
| Python 3 | Optional testing tools and GUI |

## Project Phases

### Phase I - Week 11

- Language specification
- Token definitions
- Lexical analysis
- Syntax analysis
- Lexer and parser testing

### Phase II - Week 14

- Symbol table and scope management
- Semantic analysis
- Syntax error handling
- Intermediate code generation (quadruples)
- Class and object semantic analysis
- Final testing and documentation
- Optional bonus features

## Planned Language Features

- Variable and constant declarations
- Arithmetic and logical expressions
- Assignment statements
- If-else statements
- While loops
- Repeat-until loops
- For loops
- Switch statements
- Nested blocks and scopes
- Functions
- Classes and objects
- Class attributes and methods
- Object instantiation
- Member access and modification
- Method invocation

## Project Structure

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
│   └── language_spec.md
├── examples/
├── tests/
│   ├── valid/
│   └── invalid/
└── build/
```

The `build/` directory is generated automatically and is not
tracked by Git.

# Development Environment Setup

The recommended development environment is Ubuntu 24.04 LTS
running through WSL 2 on Windows.

Developers already using Ubuntu natively can skip the WSL
installation and proceed directly to installing dependencies.

## 1. Accept the GitHub Invitation

This is a private repository.

Before cloning, make sure you have accepted the GitHub
collaboration invitation sent by the repository owner.

Repository:
https://github.com/1Ferwiz/CMPN403-Compiler

## 2. Install WSL 2 and Ubuntu

Open Windows PowerShell and check whether WSL is already installed:

```powershell
wsl --status
wsl --list --verbose
```

If Ubuntu is already installed and its WSL version is 2,
skip the installation.

Otherwise, open PowerShell as Administrator and run:

```powershell
wsl --install -d Ubuntu-24.04
```

Restart Windows if requested.

Open Ubuntu from the Windows Start menu and create your Linux
username and password if prompted.

Verify the installation from PowerShell:

```powershell
wsl --version
wsl --list --verbose
```

Make sure Ubuntu is using WSL version 2.

If your Ubuntu distribution is using WSL 1, convert it using
its actual distribution name:

```powershell
wsl --set-version Ubuntu-24.04 2
```

The distribution name may be `Ubuntu` instead of `Ubuntu-24.04`.
Use the name displayed by `wsl --list --verbose`.

Official documentation:
https://learn.microsoft.com/en-us/windows/wsl/install

## 3. Install Visual Studio Code

Download and install Visual Studio Code on Windows:

https://code.visualstudio.com/

Install the Microsoft WSL extension from Windows PowerShell:

```powershell
code --install-extension ms-vscode-remote.remote-wsl
```

Alternatively, install the WSL extension from the VS Code
Extensions panel.

Do not install a separate Linux version of VS Code inside WSL.

## 4. Install Development Dependencies

Open Ubuntu from the Start menu or Windows PowerShell:

```powershell
wsl
```

All remaining Bash commands should be executed inside Ubuntu,
not Windows PowerShell.

Update the package index:

```bash
sudo apt update
```

Install the required development tools:

```bash
sudo apt install -y build-essential flex bison gdb git python3 openssh-client
```

This installs:

- GCC and G++
- GNU Make
- Flex
- GNU Bison
- GDB
- Git
- Python 3
- OpenSSH client

## 5. Verify the Development Tools

Run:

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

The project foundation was successfully built and tested using:

| Tool | Tested Version |
|---|---|
| Ubuntu | 24.04.4 LTS |
| G++ | 13.3.0 |
| GCC | 13.3.0 |
| Flex | 2.6.4 |
| GNU Bison | 3.8.2 |
| GNU Make | 4.3 |
| GDB | 15.1 |
| Git | 2.43.0 |
| Python | 3.12.3 |

Exact patch versions do not need to match.

The compiler requires C++17 support, Bison 3.8 or newer,
and GNU Make 4.3 or newer.

## 6. Configure Git

Configure your own name and email inside Ubuntu:

```bash
git config --global user.name "Your Full Name"
git config --global user.email "your-email@example.com"
```

Use your own GitHub-associated email address.

Verify the configuration:

```bash
git config --global user.name
git config --global user.email
```

## 7. Configure GitHub SSH Authentication

SSH is the recommended authentication method for this project.

### Check Existing SSH Keys

```bash
ls -la ~/.ssh
```

Test whether GitHub authentication already works:

```bash
ssh -T git@github.com
```

If authentication succeeds, skip to the repository cloning step.

### Generate an SSH Key

If you do not already have a suitable SSH key, generate one:

```bash
ssh-keygen -t ed25519 -C "$(git config --global user.email)"
```

Press Enter to accept the default file location.

A passphrase is recommended for additional security.

Never overwrite an existing SSH key without checking it first.

### Start the SSH Agent

```bash
eval "$(ssh-agent -s)"
ssh-add ~/.ssh/id_ed25519
```

### Copy the Public Key

```bash
cat ~/.ssh/id_ed25519.pub
```

Alternatively, copy it directly to the Windows clipboard:

```bash
clip.exe < ~/.ssh/id_ed25519.pub
```

Only copy the public key ending in `.pub`.
Never share the private key.

### Add the Key to GitHub

1. Open https://github.com/settings/keys
2. Click New SSH key.
3. Enter a descriptive title, such as WSL Ubuntu.
4. Select Authentication Key.
5. Paste the public key.
6. Click Add SSH key.

### Verify Authentication

```bash
ssh -T git@github.com
```

If prompted to trust the GitHub SSH host, verify its fingerprint
against GitHub's official documentation before accepting:

https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/githubs-ssh-key-fingerprints

Successful authentication should produce a message similar to:

```text
Hi USERNAME! You've successfully authenticated,
but GitHub does not provide shell access.
```

The message about shell access is normal.

## 8. Clone the Repository

Keep the project inside the Linux filesystem for better
compatibility with Linux development tools.

```bash
cd ~
mkdir -p projects
cd projects

git clone git@github.com:1Ferwiz/CMPN403-Compiler.git

cd CMPN403-Compiler
```

Avoid cloning the repository under `/mnt/c/` when developing
with WSL.

Verify the repository:

```bash
pwd
git remote -v
git status
```

Switch to the development branch:

```bash
git switch dev
git pull --ff-only origin dev
```

## 9. Open the Project in VS Code

From the Ubuntu terminal, inside the project directory:

```bash
code .
```

On the first launch, VS Code will automatically install its
server component inside Ubuntu.

Make sure the bottom-left corner of VS Code displays:

```text
WSL: Ubuntu
```

The distribution name may vary depending on your installation.

Open the VS Code integrated terminal using Ctrl + `.

Install the Microsoft C/C++ extension:

```bash
code --install-extension ms-vscode.cpptools
```

Alternatively, use the Extensions panel and select
Install in WSL.

Official VS Code WSL documentation:
https://code.visualstudio.com/docs/remote/wsl

# Building the Compiler

Run all build commands from the root of the repository
inside Ubuntu.

## Build

```bash
make
```

Alternatively, build in parallel:

```bash
make -j
```

The build process:

1. Bison generates the C++ parser and parser header.
2. Flex generates the lexical analyzer.
3. G++ compiles the generated files and compiler source code.
4. The executable is created inside `build/`.

Generated files:

```text
build/
├── compiler
├── lexer.cpp
├── parser.cpp
└── parser.hpp
```

Additional Bison-generated headers may also be present.

## Run

```bash
./build/compiler <source-file>
```

Example:

```bash
./build/compiler tests/valid/basic.core
```

Expected output for the initial integration test:

```text
Variable declaration: x
Parsing successful.
```

## Test

Run the automated integration tests:

```bash
make test
```

The tests include both valid and invalid source programs.

The invalid test intentionally produces a syntax error.
This is expected and does not mean the test suite failed.

Expected final message:

```text
All integration tests passed.
```

## Clean

Remove all generated files:

```bash
make clean
```

## Clean Rebuild

```bash
make clean
make -j
make test
```

# Git Workflow

## Branch Structure

| Branch | Purpose |
|---|---|
| main | Stable and tested versions |
| dev | Integration and ongoing development |
| feature/* | Individual development tasks |
| fix/* | Bug fixes |
| docs/* | Documentation changes |

Do not develop directly on the main branch.

## Start a New Task

First, update the development branch:

```bash
git switch dev
git pull --ff-only origin dev
```

Create a new branch for your assigned task:

```bash
git switch -c feature/task-name
```

Examples:

```text
feature/lexer
feature/parser
feature/class-grammar
feature/symbol-table
feature/semantic-analysis
feature/quadruples
feature/tests
docs/language-spec
```

## Commit Changes

Before committing, build and test your changes:

```bash
make clean
make -j
make test
```

Review your changes:

```bash
git status
git diff
```

Stage and commit:

```bash
git add .
git commit -m "feat: describe your changes"
```

Use meaningful commit messages.

Suggested prefixes:

| Prefix | Purpose |
|---|---|
| feat | New feature |
| fix | Bug fix |
| docs | Documentation |
| test | Tests |
| refactor | Code restructuring |
| chore | Setup and maintenance |

## Push Your Branch

```bash
git push -u origin feature/task-name
```

Open a pull request on GitHub with:

- Base branch: `dev`
- Compare branch: your feature branch

Describe your changes and how they were tested.

After review and approval, merge the pull request into `dev`.

## Update Your Feature Branch

When new changes are merged into `dev`:

```bash
git fetch origin
git merge origin/dev
```

Resolve any conflicts, then rebuild and test before pushing.

# Development Guidelines

- Use C++17.
- Keep compiler components modular.
- Use meaningful names for variables and functions.
- Keep grammar rules readable.
- Avoid unnecessary external dependencies.
- Add tests for new language features.
- Test valid and invalid source programs.
- Update documentation when language syntax changes.
- Do not commit generated files or compiled executables.
- Do not commit credentials or private SSH keys.
- Coordinate changes to shared grammar and lexer files.
- Review changes before merging into the development branch.

# Troubleshooting

## Command Not Found: flex or bison

```bash
sudo apt update
sudo apt install -y flex bison
```

## SSH Permission Denied (publickey)

Check that your public SSH key is registered on GitHub.

Start the SSH agent and load your key if needed:

```bash
eval "$(ssh-agent -s)"
ssh-add ~/.ssh/id_ed25519
ssh -T git@github.com
```

## Repository Not Found

Make sure you accepted the collaboration invitation and are
authenticated using the correct GitHub account.

## Makefile: Missing Separator

Makefile recipe commands must begin with a real TAB character,
not spaces.

## Build Errors After Pulling Changes

Try a clean rebuild:

```bash
make clean
make -j
make test
```

## VS Code Is Not Connected to WSL

Open Ubuntu, navigate to the project directory, and run:

```bash
code .
```

Verify the WSL indicator in the bottom-left corner of VS Code.

## Compiler Cannot Open a Source File

Make sure you are inside the repository root and the input
file exists.

```bash
pwd
ls tests/valid/
```

# Current Implementation

The initial compiler foundation supports a minimal integer
variable declaration to verify the integration between Flex,
Bison and C++17.

The complete language specification, lexical analyzer, and
grammar will be implemented during Phase I.

Symbol table management, semantic analysis and quadruple
generation will be implemented during Phase II.

# Project Status

| Milestone | Status |
|---|---|
| Technology selection | Completed |
| Development environment setup | Completed |
| GitHub repository setup | Completed |
| Flex/Bison/C++17 integration | Completed |
| Phase I - Language design | Pending |
| Phase I - Lexer | Pending |
| Phase I - Parser | Pending |
| Phase I - Testing | Pending |
| Phase II | Pending |

## Course Information

- University: Cairo University
- Faculty: Faculty of Engineering
- Course: CMP(N)403 - Languages and Compilers
