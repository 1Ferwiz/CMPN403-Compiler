
# CoreLang - Token Specification

Version: 1.0
Phase: I - Lexical Analysis
Status: Implemented and tested

## 1. Introduction

This document defines the lexical tokens recognized by the
CoreLang compiler.

The lexical analyzer is implemented using Flex and
communicates with the GNU Bison C++ parser through
typed token constructors.

CoreLang is case-sensitive.

## 2. Token Summary

| Category | Count |
|---|---:|
| Reserved keywords | 24 |
| Identifiers and literals | 5 |
| Operators | 23 |
| Delimiters | 7 |
| Scanner-control tokens | 2 |
| Total | 61 |

## 3. Reserved Keywords

Keywords cannot be used as identifiers.

| Lexeme | Token | Description |
|---|---|---|
| int | INT_TYPE | Integer type |
| float | FLOAT_TYPE | Floating-point type |
| bool | BOOL_TYPE | Boolean type |
| string | STRING_TYPE | String type |
| char | CHAR_TYPE | Single ASCII character type |
| void | VOID_TYPE | No return value |
| const | CONST | Constant declaration |
| if | IF | Conditional statement |
| else | ELSE | Alternative branch |
| while | WHILE | While loop |
| for | FOR | For loop |
| repeat | REPEAT | Repeat-until body |
| until | UNTIL | Repeat-until condition |
| do | DO | Do-while body |
| switch | SWITCH | Switch statement |
| case | CASE | Case label |
| default | DEFAULT | Default case |
| break | BREAK | Exit loop or switch |
| continue | CONTINUE | Continue loop |
| return | RETURN | Return from function |
| true | TRUE | Boolean true |
| false | FALSE | Boolean false |
| class | CLASS | Class declaration |
| this | THIS | Current object |

Keywords do not require additional semantic values.

## 4. Identifiers

Token: IDENTIFIER

Regular expression:

    [a-zA-Z_][a-zA-Z0-9_]*

Semantic value: std::string

Identifiers represent:

- Variables.
- Constants.
- Functions.
- Parameters.
- Classes.
- Objects.
- Attributes.
- Methods.
- Constructor names.

Class names are recognized as ordinary identifiers.

Examples:

    x
    student
    Student
    _count
    MAX_SIZE

Keyword rules must appear before the identifier rule
in the Flex specification.

## 5. Literals

### 5.1 Integer Literals

Token: INT_LITERAL

Regular expression:

    [0-9]+

Semantic value: std::string

Examples:

    0
    42
    1000

Negative values are represented using the MINUS token
followed by a numeric literal.

### 5.2 Floating-Point Literals

Token: FLOAT_LITERAL

Regular expression:

    [0-9]+\.[0-9]+

Semantic value: std::string

Examples:

    0.5
    3.14
    100.0

Scientific notation is not supported.

A decimal point must have digits on both sides.

### 5.3 String Literals

Token: STRING_LITERAL

Regular expression:

    \"([^\"\\\r\n]|\\[nt\"\\])*\"

Semantic value: std::string

Examples:

    ""
    "Hello"
    "CoreLang"
    "Hello\nWorld"
    "She said \"Hello\""

Supported escape sequences:

    \n    Newline
    \t    Tab
    \"    Double quote
    \\    Backslash

The lexer preserves the original literal spelling.

Invalid escapes, raw newlines inside strings and
unterminated strings produce lexical errors.

### 5.4 Boolean Literals

Boolean literals are recognized as reserved keywords.

| Lexeme | Token |
|---|---|
| true | TRUE |
| false | FALSE |

A separate BOOL_LITERAL token is not required.

### 5.5 Character Literals

Token: CHAR_LITERAL

Semantic value: std::string (the original quoted spelling).

A character literal contains exactly one printable ASCII character,
excluding an unescaped single quote or backslash, or one supported escape.

Examples:

    'A'
    '#'
    ' '
    '\n'
    '\t'
    '\r'
    '\0'
    '\''
    '\\'

Invalid escapes, empty and multiple-character literals, raw control or
non-ASCII bytes, newlines and unterminated literals produce lexical errors.

## 6. Arithmetic Operators

| Lexeme | Token | Description |
|---|---|---|
| + | PLUS | Addition or unary plus |
| - | MINUS | Subtraction or unary minus |
| * | MUL | Multiplication |
| / | DIV | Division |
| % | MOD | Modulo |

## 7. Relational Operators

| Lexeme | Token | Description |
|---|---|---|
| < | LT | Less than |
| > | GT | Greater than |
| <= | LEQ | Less than or equal |
| >= | GEQ | Greater than or equal |

## 8. Equality Operators

| Lexeme | Token | Description |
|---|---|---|
| == | EQ | Equality |
| != | NEQ | Inequality |

## 9. Logical Operators

| Lexeme | Token | Description |
|---|---|---|
| && | AND | Logical AND |
| \|\| | OR | Logical OR |
| ! | NOT | Logical negation |

## 10. Assignment Operators

| Lexeme | Token | Description |
|---|---|---|
| = | ASSIGN | Assignment |
| += | PLUS_ASSIGN | Addition assignment |
| -= | MINUS_ASSIGN | Subtraction assignment |
| *= | MUL_ASSIGN | Multiplication assignment |
| /= | DIV_ASSIGN | Division assignment |
| %= | MOD_ASSIGN | Modulo assignment |

## 11. Increment and Decrement

| Lexeme | Token | Description |
|---|---|---|
| ++ | INC | Increment |
| -- | DEC | Decrement |

Prefix and postfix forms use the same lexical tokens.

The parser determines their syntactic positions.

## 12. Member Access

| Lexeme | Token | Description |
|---|---|---|
| . | DOT | Object member access |

Example:

    student.grade

Token sequence:

    IDENTIFIER DOT IDENTIFIER

The DOT token is also used with THIS.

Example:

    this.grade

Token sequence:

    THIS DOT IDENTIFIER

## 13. Delimiters

| Lexeme | Token | Description |
|---|---|---|
| ( | LPAREN | Opening parenthesis |
| ) | RPAREN | Closing parenthesis |
| { | LBRACE | Opening brace |
| } | RBRACE | Closing brace |
| ; | SEMICOLON | Statement terminator |
| , | COMMA | List separator |
| : | COLON | Switch label separator |

Square brackets are not supported because arrays
are outside the initial language scope.

## 14. Scanner-Control Tokens

| Token | Description |
|---|---|
| END | End of source file |
| INVALID | Invalid lexical input |

END is associated with Bison token number zero.

INVALID is returned when the lexer encounters
invalid input.

INVALID is not accepted by normal grammar productions.

## 15. Whitespace

Regular expression:

    [ \t\r\n]+

Whitespace does not generate tokens.

The lexer must update line and column information
while processing whitespace.

## 16. Comments

### 16.1 Single-Line Comments

Regular expression:

    "//"[^\r\n]*

A single-line comment extends to the end of the line
or the end of the source file.

### 16.2 Multi-Line Comments

A multi-line comment starts with:

    /*

And ends with:

    */

The exclusive Flex start condition COMMENT is used to
process multi-line comments.

Nested multi-line comments are not supported.

Reaching the end of the source file before closing
a multi-line comment produces a lexical error.

Comments do not generate tokens.

## 17. Semantic Values

The following tokens carry std::string values:

    IDENTIFIER
    INT_LITERAL
    FLOAT_LITERAL
    STRING_LITERAL
    CHAR_LITERAL

The remaining tokens do not carry semantic values.

Source locations are maintained separately from
semantic values.

Numeric literal conversion and range validation
will be handled during subsequent analysis.

## 18. Lexical Matching Rules

Flex uses longest-match behavior.

When multiple rules match the same number of characters,
the rule appearing first in the specification is selected.

Implementation rules:

- Reserved keywords appear before identifiers.
- Multi-character operators are grouped before
  single-character operators for clarity.
- Floating-point literal rules appear before
  integer literal rules.
- Comments are recognized before ordinary division.
- Strings are processed using the exclusive STRING and
  STRING_ERROR start conditions.
- The exclusive CHARACTER start condition scans single-quoted literals.
- Whitespace is ignored.
- Unknown characters are handled by the final
  fallback rule.

## 19. Source Locations

Each emitted token must contain its source location.

Locations include:

- Starting line.
- Starting column.
- Ending line.
- Ending column.

Line and column numbering start at one.

Whitespace and comments must update locations even
though they do not generate tokens.

The implementation uses Bison location support.

Locations are half-open ranges with one-based line and
column numbering. LF, CRLF and lone CR line endings are
supported. CRLF is counted as a single newline.

Tabs advance the column by one character.

The YY_USER_ACTION macro updates the source location for
each matched lexeme.

## 20. Lexical Errors

The lexer must detect:

- Unknown characters.
- Unsupported characters.
- Invalid string escape sequences.
- Unterminated string literals.
- Unterminated multi-line comments.

Example:

    int x = @;

The lexer must report the invalid character and
propagate lexical failure to the compiler.

Invalid characters must not be silently discarded.

## 21. Example Token Streams

### Variable Declaration

Source:

    int x = 10;

Tokens:

    INT_TYPE
    IDENTIFIER("x")
    ASSIGN
    INT_LITERAL("10")
    SEMICOLON
    END

### Arithmetic Expression

Source:

    x = -5 + 2 * 3;

Tokens:

    IDENTIFIER("x")
    ASSIGN
    MINUS
    INT_LITERAL("5")
    PLUS
    INT_LITERAL("2")
    MUL
    INT_LITERAL("3")
    SEMICOLON
    END

### Object Declaration

Source:

    Student s(90);

Tokens:

    IDENTIFIER("Student")
    IDENTIFIER("s")
    LPAREN
    INT_LITERAL("90")
    RPAREN
    SEMICOLON
    END

### Method Invocation

Source:

    s.setGrade(95);

Tokens:

    IDENTIFIER("s")
    DOT
    IDENTIFIER("setGrade")
    LPAREN
    INT_LITERAL("95")
    RPAREN
    SEMICOLON
    END

### Current Object Access

Source:

    this.grade = grade;

Tokens:

    THIS
    DOT
    IDENTIFIER("grade")
    ASSIGN
    IDENTIFIER("grade")
    SEMICOLON
    END

### Do-While Loop

Source:

    do {
        x++;
    } while (x < 10);

Tokens:

    DO
    LBRACE
    IDENTIFIER("x")
    INC
    SEMICOLON
    RBRACE
    WHILE
    LPAREN
    IDENTIFIER("x")
    LT
    INT_LITERAL("10")
    RPAREN
    SEMICOLON
    END

## 22. Integration Contract

The parser declares the token types.

The lexer includes the generated parser header and
returns Bison C++ symbol objects using token constructors.

Token names in lexer.l and parser.y must match
the definitions in this document.

Any changes to the token contract must be coordinated
between the lexer and parser implementations.


## 23. Validation Status

The complete lexical analyzer is implemented in src/lexer.l.

Its 61 distinct token constructors match all 61 named token
declarations in src/parser.y.

The implementation uses the exclusive Flex start conditions:

- COMMENT: scanning multi-line comments.
- STRING: scanning string literal contents.
- STRING_ERROR: discarding malformed string contents if
  scanning continues after a reported error.
- CHARACTER: validating one single-quoted character or escape.

Invalid lexical input produces a location-aware diagnostic
and returns INVALID to the parser. The parser may subsequently
report a syntax error for that invalid token.

The integrated compiler passed all 169 Phase I end-to-end tests.
These include keyword recognition, numeric and character literals,
comments, valid and invalid string and character escapes, malformed
input, source locations, line endings and EOF handling.

The tests are available in tests/phase1_tests.py and can be
executed with:

    make test-phase1

The tests validate selected observable scanner behavior through
the integrated compiler. They do not constitute an exhaustive
standalone token-stream verification.
