# CMP(N)403 CoreLang - Final Report

The integration review started from `f621533` on `feature/phase2-integration`. For the submission record, run `git rev-parse HEAD` on the final committed checkout and include the result with the exported report.

### Contributions recorded in Git

| Git author | Work recorded in the repository |
|---|---|
| Alfred Ferwiz | Project foundation, language design, parser, Phase I validation, symbol table and Phase II architecture |
| mohamedabdlhafiz | Flex lexer implementation |
| retajhussein | Shared token interface, AST and recovery, semantic and flow analysis, quadruples, reporting, GUI and integration tests |

These credits reflect commit authorship. The team should confirm the official roster and any shared work before submission.

## 1. Project overview and tools

CoreLang is a small C-like language (`.core` files) with primitive types, constants, functions, control flow and classes. The compiler reads one source file and prints: syntax/semantic diagnostics, the scoped symbol table and the quadruples. `--json` prints the same data as one JSON document (schema version 1); `--syntax-only` only parses.

Pipeline: Flex lexer -> Bison C++ parser (builds an AST, recovers from errors) -> semantic analysis (scoped symbol table, type checks) -> flow analysis (initialization, return paths, unused symbols) -> quadruple generator + verifier -> report. Diagnostics from all phases go to one collector with line/column.

Tools: Flex, GNU Bison 3.8+, g++ (C++17), GNU Make, Python 3 (tests), optional Tkinter (GUI).

## 2. Tokens

The complete catalog of the 61 tokens (keywords, identifiers, literals, operators, delimiters) is in [tokens.md](tokens.md), including class tokens (`class`, `this`, `.`). Whitespace and `//`, `/* */` comments are skipped. Unexpected characters, bad escapes, unterminated strings and comments are lexical errors with line/column, and parsing continues.

| Token | Spelling or meaning |
|---|---|
| `END` | `end of file` |
| `INVALID` | `invalid character` |
| `INT_TYPE` | `int` |
| `FLOAT_TYPE` | `float` |
| `BOOL_TYPE` | `bool` |
| `STRING_TYPE` | `string` |
| `CHAR_TYPE` | `char` |
| `VOID_TYPE` | `void` |
| `CONST` | `const` |
| `IF` | `if` |
| `ELSE` | `else` |
| `WHILE` | `while` |
| `FOR` | `for` |
| `REPEAT` | `repeat` |
| `UNTIL` | `until` |
| `DO` | `do` |
| `SWITCH` | `switch` |
| `CASE` | `case` |
| `DEFAULT` | `default` |
| `BREAK` | `break` |
| `CONTINUE` | `continue` |
| `RETURN` | `return` |
| `TRUE` | `true` |
| `FALSE` | `false` |
| `CLASS` | `class` |
| `THIS` | `this` |
| `IDENTIFIER` | `identifier` |
| `INT_LITERAL` | `integer literal` |
| `FLOAT_LITERAL` | `floating-point literal` |
| `STRING_LITERAL` | `string literal` |
| `CHAR_LITERAL` | `character literal` |
| `PLUS` | `+` |
| `MINUS` | `-` |
| `MUL` | `*` |
| `DIV` | `/` |
| `MOD` | `%` |
| `LT` | `<` |
| `GT` | `>` |
| `LEQ` | `<=` |
| `GEQ` | `>=` |
| `EQ` | `==` |
| `NEQ` | `!=` |
| `AND` | `&&` |
| `OR` | `\|\|` |
| `NOT` | `!` |
| `ASSIGN` | `=` |
| `PLUS_ASSIGN` | `+=` |
| `MINUS_ASSIGN` | `-=` |
| `MUL_ASSIGN` | `*=` |
| `DIV_ASSIGN` | `/=` |
| `MOD_ASSIGN` | `%=` |
| `INC` | `++` |
| `DEC` | `--` |
| `DOT` | `.` |
| `LPAREN` | `(` |
| `RPAREN` | `)` |
| `LBRACE` | `{` |
| `RBRACE` | `}` |
| `SEMICOLON` | `;` |
| `COMMA` | `,` |
| `COLON` | `:` |

## 3. Quadruples

Format: `(op, arg1, arg2, result)`, `_` = empty. Output is split into `[layout]`, `[main]` and one region per function/method/constructor; temporaries `tN` and labels `LN` are per region.

| Opcode | Meaning | Example |
|---|---|---|
| ASSIGN | copy arg1 into result | `(ASSIGN, t2, _, x#1)` |
| ADD SUB MUL DIV MOD | arithmetic | `(ADD, 5, t1, t2)` |
| LT LE GT GE EQ NE | comparison -> bool | `(GT, v#1, 1, t4)` |
| NEG, NOT | unary minus / logical not | `(NEG, x#1, _, t1)` |
| I2F | int -> float widening | `(I2F, v#1, _, t2)` |
| LABEL | define label | `(LABEL, _, _, L1)` |
| JMP | unconditional jump | `(JMP, _, _, L2)` |
| JMP_IF_FALSE / JMP_IF_TRUE | conditional jump | `(JMP_IF_FALSE, t4, _, L1)` |
| PARAM | incoming parameter slot (slot 0 = `this` in members) | `(PARAM, 1, _, a#1)` |
| ARG | outgoing argument, slot number | `(ARG, 5, 1, _)` |
| CALL | call function, arg count, result temp | `(CALL, square, 1, t1)` |
| RET | return value or none | `(RET, t1, _, _)` |
| CLASS | declare class in layout | `(CLASS, Counter, _, _)` |
| FIELD | attribute, default, owner class | `(FIELD, Counter.value, 1, Counter)` |
| OBJ_NEW | allocate object with defaults | `(OBJ_NEW, Counter, _, c#1)` |
| LOAD_FIELD | read attribute | `(LOAD_FIELD, this, Counter.value, t1)` |
| STORE_FIELD | write attribute | `(STORE_FIELD, this, Counter.value, t2)` |
| CALL_METHOD | call method (receiver is ARG 0) | `(CALL_METHOD, Counter.get, 1, t1)` |
| CALL_CTOR | run constructor after OBJ_NEW | `(CALL_CTOR, Counter.Counter, 2, _)` |

Lowering: precedence follows the grammar; `&&`/`||` short-circuit with labels; if/while/for/do-while/repeat-until/switch use labels and jumps (switch falls through; `break`/`continue` jump to the nearest exit/continuation); arguments are evaluated left to right, then emitted as consecutive ARGs before the call. Details: [phase2/IR.md](phase2/IR.md).

### Language extensions

Characters retain their single-quoted literal spelling in the IR and
support typed declarations, fields, parameters, results and comparisons.
Prefix and postfix updates use the existing ADD/SUB operations with
writes to the target. A postfix update saves its original value when
used in an expression; a prefix update yields the new temporary.

An if or else accepts a single statement or a block, and an else binds
to the nearest unmatched if. Default parameters are type-checked at
declaration time and omitted arguments are filled at the call site using
the existing ARG and CALL instruction conventions. Default expressions
contain literals and pure operators, and required parameters precede
optional parameters.

## 4. Classes and objects

Source:

```
class Counter {
    int value = 1;
    Counter(int s) { this.value = s; }
    void inc(int a) { this.value += a; }
    int get() { return this.value; }
};
Counter c(5);
c.inc(2);
int v = c.get();
float f = v;
bool b = v > 1 && f < 2.5;
```

Quadruples:

```
[layout]
(CLASS, Counter, _, _)
(FIELD, Counter.value, 1, Counter)
[main]
(OBJ_NEW, Counter, _, c#1)
(ARG, c#1, 0, _)
(ARG, 5, 1, _)
(CALL_CTOR, Counter.Counter, 2, _)
(ARG, c#1, 0, _)
(ARG, 2, 1, _)
(CALL_METHOD, Counter.inc, 2, _)
(ARG, c#1, 0, _)
(CALL_METHOD, Counter.get, 1, t1)
(ASSIGN, t1, _, v#1)
(I2F, v#1, _, t2)
(ASSIGN, t2, _, f#1)
(GT, v#1, 1, t4)
(JMP_IF_FALSE, t4, _, L1)
(LT, f#1, 2.5, t5)
(ASSIGN, t5, _, t3)
(JMP, _, _, L2)
(LABEL, _, _, L1)
(ASSIGN, false, _, t3)
(LABEL, _, _, L2)
(ASSIGN, t3, _, b#1)
[constructor Counter.Counter]
(PARAM, 0, _, this)
(PARAM, 1, _, s#1)
(STORE_FIELD, this, Counter.value, s#1)
(RET, _, _, _)
[method Counter.inc]
(PARAM, 0, _, this)
(PARAM, 1, _, a#1)
(LOAD_FIELD, this, Counter.value, t1)
(ADD, t1, a#1, t2)
(STORE_FIELD, this, Counter.value, t2)
(RET, _, _, _)
[method Counter.get]
(PARAM, 0, _, this)
(LOAD_FIELD, this, Counter.value, t1)
(RET, t1, _, _)
```

| Syntax / token | Quadruples |
|---|---|
| `class C { ... };` | CLASS, FIELD (one per attribute) |
| `C obj(args);` | OBJ_NEW, then CALL_CTOR if a constructor exists |
| `this.x`, `obj.x`, implicit `x` | LOAD_FIELD / STORE_FIELD |
| `obj.m(args)` | ARG 0 = receiver, ARG 1.. = arguments, CALL_METHOD |
| `int -> float` argument/assignment | I2F |

Several objects of one class have independent symbols (`c#1`, `d#1`) and storage. Constructors are named like the class, have no return type, may be omitted (defaults only), and cannot be duplicated or return a value.

## 5. Symbol table, diagnostics and semantics

The symbol table is scoped: global, class, constructor/method/function and block scopes, each with a parent, stable symbol IDs, type or signature, owner and position. Shadowing is allowed; a same-scope redeclaration is an error. Output example (for the class above): see `examples/demo.core` run.

Checks implemented: duplicate declarations and classes, undeclared variables/functions/classes/objects, type mismatches (operands, initialization, assignment, conditions, returns, switch), attribute/method existence, method and function argument count and types, constant writes, misplaced break/continue, invalid return/this, duplicate case/member, use before initialization, missing return, unused variables/parameters (warnings, exit 0). Bonuses: constructors, int->float `I2F`, the extra checks above, and the GUI.

Syntax error handling: the parser recovers at `;` and `)` so several independent errors are reported in one run; lexical errors are reported alongside.

Recovered declarations remain visible in a partial symbol table. Flow checks require a complete parse, so usage is omitted in text and returned as `null` in JSON after a parse error. No quadruples are emitted on failure. On a complete parse, `false && rhs` and `true || rhs` skip reads and writes in `rhs`. The opposite literal cases always evaluate it.

The invalid demo (`examples/invalid.core`) retains `b`, `f` and `c` and reports all three errors below.

```
Syntax error at line 2, column 9: syntax error, unexpected ;
Syntax error at line 4, column 5: syntax error, unexpected =
Semantic error at line 6, column 9: type mismatch in initializer of 'c': expected int, got float
```

Semantic example (`examples/semantic_errors.core`):

```
Semantic error at line 7, column 5: duplicate declaration of 'x'
Semantic error at line 9, column 3: class 'Point' has no attribute 'z'
Semantic error at line 10, column 7: type mismatch in assignment to 'p.x': expected int, got string
Semantic error at line 11, column 1: undeclared object 'q'
Semantic error at line 12, column 1: unknown class 'Missing'
Semantic warning at line 6, column 5: variable 'x' is declared but never used
Semantic warning at line 12, column 9: variable 'm' is declared but never used
Semantic warning at line 13, column 5: variable 'unused' is declared but never used
Semantic warning at line 15, column 5: variable 'v' is declared but never used
Semantic error at line 15, column 9: variable 'u' is used before it is initialized
```

## 6. Reproduction and evidence

```
make clean
make -j2 -k test-all
./build/compiler examples/demo.core
./build/compiler --json examples/demo.core
python3 gui/app.py
```

The clean Ubuntu 24.04 WSL run passed **495/495** automated tests across seven suites. These include 2 smoke, 90 parser, 169 Phase I, 9 Phase II declaration, 168 semantic, 27 quadruple and 30 integration cases (CLI, JSON and headless GUI logic). Live GUI checks passed for character highlighting, update expressions, unbraced conditionals, default arguments and error reporting.

Exit codes: 0 success (warnings allowed), 1 invalid source or usage, 2 internal error.

GUI: Tkinter editor with Open, Compile, compiler path selection and Diagnostics / Symbol table / Quadruples tabs; it runs the same binary with `--json`. Its logic is tested headless and it was also launched manually on `examples/demo.core`:

![GUI - Diagnostics tab](images/gui_diagnostics.png)

![GUI - Symbol table tab](images/gui_symbols.png)

![GUI - Quadruples tab](images/gui_quadruples.png)
