
# CoreLang - Context-Free Grammar

Version: 1.0
Phase: I - Syntax Analysis
Status: Implemented and tested

## 1. Introduction

This document defines the context-free grammar (CFG)
of the CoreLang programming language.

The grammar is implemented using GNU Bison with
its C++ LALR parser interface.

The grammar describes syntax only.

Semantic restrictions involving types, declarations,
initialization and scopes are checked during Phase II.

## 2. Formal Definition

The grammar is defined as:

    G = (V, T, P, S)

Where:

    V = Set of nonterminals
    T = Set of terminals
    P = Set of production rules
    S = Start symbol

Start symbol:

    program

## 3. Notation

- Uppercase names represent terminal tokens.
- Lowercase names represent nonterminals.
- -> introduces a production.
- | separates alternatives.
- epsilon represents an empty production.
- Names ending in _opt represent optional constructs.

All terminal names match docs/tokens.md.

## 4. Program Structure

    program
        -> global_items

    global_items
        -> epsilon
        | global_items global_item

    global_item
        -> block_item
        | function_definition

    block_items
        -> epsilon
        | block_items block_item

    block_item
        -> declaration SEMICOLON
        | class_definition
        | statement

An empty source file is syntactically valid.

Global executable statements are supported.

A main function is not required.

Ordinary functions may only be defined globally.

Classes may be declared globally or inside blocks.

## 5. Primitive Types

    primitive_type
        -> INT_TYPE
        | FLOAT_TYPE
        | BOOL_TYPE
        | STRING_TYPE
        | CHAR_TYPE

VOID_TYPE is not included in primitive_type because
void variables, attributes and parameters are invalid.

User-defined class types are handled through
object declarations.

## 6. Declarations

    declaration
        -> primitive_declaration
        | constant_declaration
        | object_declaration

### 6.1 Primitive Variable Declarations

    primitive_declaration
        -> primitive_type declarators

    declarators
        -> declarator
        | declarators COMMA declarator

    declarator
        -> IDENTIFIER
        | IDENTIFIER ASSIGN expression

Examples:

    int x;
    int y = 10;
    float price = 12.5;
    int a, b, c;
    int x = 1, y = 2, z;

### 6.2 Constant Declarations

    constant_declaration
        -> CONST primitive_type IDENTIFIER ASSIGN expression

Examples:

    const int MAX = 100;
    const float PI = 3.14;
    const bool DEBUG = true;

Constants must have an initializer.

One constant is declared per declaration.

### 6.3 Object Declarations

    object_declaration
        -> IDENTIFIER IDENTIFIER constructor_arguments_opt

    constructor_arguments_opt
        -> epsilon
        | LPAREN arguments_opt RPAREN

Examples:

    Student s;
    Student s();
    Student s(90);
    Student s("John", 95);

The first IDENTIFIER represents the class name.

The second IDENTIFIER represents the object name.

The semantic analyzer validates class existence
and constructor compatibility.

One object is declared per declaration.

## 7. Functions

    function_definition
        -> primitive_type IDENTIFIER
           LPAREN parameters_opt RPAREN block
        | VOID_TYPE IDENTIFIER
           LPAREN parameters_opt RPAREN block

    parameters_opt
        -> epsilon
        | parameters

    parameters
        -> parameter
        | parameters COMMA parameter

    parameter
        -> primitive_type IDENTIFIER parameter_default_opt

    parameter_default_opt
        -> epsilon
        | ASSIGN expression

Examples:

    int add(int a, int b) {
        return a + b;
    }

    void reset() {
        return;
    }

    int getNumber() {
        return 10;
    }

Function prototypes are not supported.

Function parameters and return values are restricted
to primitive types, with void also allowed as a
return type.

Trailing parameters may specify default expressions. The semantic pass
requires a compatible type and an expression composed only of literals
and pure operators. Omitted arguments use the validated defaults.
The parameter production is shared by functions, methods and constructors.

## 8. Arguments

    arguments_opt
        -> epsilon
        | arguments

    arguments
        -> expression
        | arguments COMMA expression

Arguments are reused by:

- Function calls.
- Method calls.
- Object construction.

Examples:

    reset()
    add(5, 3)
    add(square(2), square(3))
    student.setGrade(95)

## 9. Classes

    class_definition
        -> CLASS IDENTIFIER LBRACE
           class_members RBRACE SEMICOLON

    class_members
        -> epsilon
        | class_members class_member

    class_member
        -> attribute_declaration SEMICOLON
        | function_definition
        | constructor_definition

Examples:

    class Student {
        string name;
        int grade;
    };

    class Empty {
    };

Class names are ordinary IDENTIFIER tokens.

The semicolon after the class body is mandatory.

## 10. Class Attributes

    attribute_declaration
        -> primitive_type IDENTIFIER attribute_initializer_opt

    attribute_initializer_opt
        -> epsilon
        | ASSIGN signed_literal

    signed_literal
        -> literal
        | PLUS INT_LITERAL
        | MINUS INT_LITERAL
        | PLUS FLOAT_LITERAL
        | MINUS FLOAT_LITERAL

Examples:

    int grade;
    int speed = 10;
    float temperature = -2.5;
    bool active = true;
    string name = "Unknown";

Attributes may have literal initializers.

General expressions are not supported as
attribute initializers.

One attribute is declared per declaration.

## 11. Class Methods

Class methods reuse function_definition.

Example:

    class Student {
        int grade;

        void setGrade(int value) {
            this.grade = value;
        }

        int getGrade() {
            return this.grade;
        }
    };

The enclosing class determines whether a function
definition represents a method.

Method names, parameters and return types are
validated during semantic analysis.

## 12. Constructors - Planned Bonus

    constructor_definition
        -> IDENTIFIER LPAREN parameters_opt RPAREN block

Example:

    class Student {
        int grade;

        Student(int grade) {
            this.grade = grade;
        }
    };

    Student s(95);

The parser recognizes the constructor structure.

The semantic analyzer validates that:

- The constructor name matches the class name.
- No more than one constructor exists per class.
- Constructor arguments are compatible.
- Constructors do not return values.

## 13. References and Member Access

    reference
        -> IDENTIFIER
        | IDENTIFIER DOT IDENTIFIER
        | THIS DOT IDENTIFIER

Examples:

    x
    student.grade
    this.grade

A reference may identify a variable, constant,
attribute or callable name depending on context.

The semantic analyzer determines its actual
symbol category.

Nested member chains are not supported.

Bare THIS is not supported.

## 14. Function and Method Calls

    call
        -> reference LPAREN arguments_opt RPAREN

Examples:

    reset()
    add(5, 3)
    student.getGrade()
    student.setGrade(95)
    this.getGrade()

Calls may appear as standalone statements
or inside expressions.

The semantic analyzer verifies callable symbols,
argument counts, argument types and return types.

## 15. Assignment Statements

    assignment
        -> reference assignment_operator expression

    assignment_operator
        -> ASSIGN
        | PLUS_ASSIGN
        | MINUS_ASSIGN
        | MUL_ASSIGN
        | DIV_ASSIGN
        | MOD_ASSIGN

Examples:

    x = 5;
    x += 10;
    x -= 2;
    student.grade = 95;
    this.grade += 5;

Assignment targets must be writable symbols.

Assignments to constants are semantic errors.

Assignments are not general expressions.

## 16. Increment and Decrement

    update
        -> update_expression

    update_expression
        -> prefix_update
        | postfix_update

    prefix_update
        -> INC reference
        | DEC reference

    postfix_update
        -> reference INC
        | reference DEC

Examples:

    x++;
    x--;
    ++x;
    --x;
    student.grade++;
    ++this.grade;

Increment and decrement are supported in expressions, standalone
statements and for-loop updates. The operand is a reference to a
mutable int or float variable or field; postfix yields the old value
and prefix yields the new value.

## 17. Statements

    statement
        -> assignment SEMICOLON
        | update SEMICOLON
        | call SEMICOLON
        | if_statement
        | while_statement
        | do_while_statement
        | repeat_statement
        | for_statement
        | switch_statement
        | break_statement
        | continue_statement
        | return_statement
        | block
        | SEMICOLON

An isolated semicolon represents an empty statement.

General expression statements such as:

    a + b;

are not supported.

Function and method call statements are supported.

## 18. Blocks

    block
        -> LBRACE block_items RBRACE

Examples:

    {
        int x = 10;
        x++;
    }

    {
        int x = 10;

        {
            int y = x + 5;
        }
    }

Each block introduces a lexical scope.

Declarations may appear before or between statements.

Empty blocks are supported.

## 19. Conditional Statements

    if_statement
        -> IF LPAREN expression RPAREN statement else_opt

    else_opt
        -> epsilon
        | ELSE statement

Examples:

    if (x > 0) {
        x--;
    }

    if (x > 0) {
        result = 1;
    } else {
        result = 0;
    }

    if (x > 0) {
        result = 1;
    } else if (x == 0) {
        result = 0;
    } else {
        result = -1;
    }

A conditional body may be a block or a single statement. A declaration
requires a block. An else belongs to the nearest unmatched if; the
parser gives ELSE higher precedence than the empty else_opt rule to
resolve that association. Else-if is an IF statement following ELSE.

Conditions must evaluate to bool.

## 20. While Loops

    while_statement
        -> WHILE LPAREN expression RPAREN block

Example:

    while (x > 0) {
        x--;
    }

The condition is evaluated before the body.

## 21. Do-While Loops

    do_while_statement
        -> DO block WHILE LPAREN expression RPAREN SEMICOLON

Example:

    do {
        x++;
    } while (x < 10);

The body executes at least once.

The loop continues while the condition is true.

This is an additional CoreLang feature.

## 22. Repeat-Until Loops

    repeat_statement
        -> REPEAT block UNTIL LPAREN expression RPAREN SEMICOLON

Example:

    repeat {
        x++;
    } until (x == 10);

The body executes at least once.

The loop terminates when the condition becomes true.

## 23. For Loops

    for_statement
        -> FOR LPAREN for_init_opt SEMICOLON
           expression_opt SEMICOLON for_update_opt
           RPAREN block

    for_init_opt
        -> epsilon
        | primitive_declaration
        | assignment

    expression_opt
        -> epsilon
        | expression

    for_update_opt
        -> epsilon
        | assignment
        | update

Examples:

    for (int i = 0; i < 10; i++) {
        sum += i;
    }

    for (i = 0; i < 10; i += 2) {
        sum += i;
    }

    for (;;) {
        break;
    }

For-loop initialization, condition and update
clauses may be omitted.

An omitted condition represents true.

The initialization clause does not contain an
additional semicolon.

Variables declared in the initialization clause
are scoped to the loop.

## 24. Switch Statements

    switch_statement
        -> SWITCH LPAREN expression RPAREN LBRACE
           case_sections default_opt RBRACE

    case_sections
        -> epsilon
        | case_sections case_section

    case_section
        -> CASE signed_integer COLON block_items

    signed_integer
        -> INT_LITERAL
        | PLUS INT_LITERAL
        | MINUS INT_LITERAL

    default_opt
        -> epsilon
        | DEFAULT COLON block_items

Example:

    switch (choice) {
        case 1:
            result = 10;
            break;

        case -2:
            result = 20;
            break;

        default:
            result = 0;
    }

Rules:

- The controlling expression must have type int.
- Case labels are signed integer literals.
- Duplicate case values are semantic errors.
- At most one default section is allowed.
- Default must appear last when present.
- Fall-through is supported.
- Break exits the nearest enclosing switch or loop.

The entire switch body introduces a shared scope.

Explicit blocks introduce additional nested scopes.

## 25. Break and Continue

    break_statement
        -> BREAK SEMICOLON

    continue_statement
        -> CONTINUE SEMICOLON

Examples:

    break;
    continue;

Their enclosing context is validated during
semantic analysis.

## 26. Return Statements

    return_statement
        -> RETURN expression_opt SEMICOLON

Examples:

    return;
    return x;
    return a + b;
    return student.getGrade();

The semantic analyzer checks the enclosing function,
method or constructor and its return requirements.

## 27. Expressions

Expressions are organized into precedence levels.

    expression
        -> logical_or

### 27.1 Logical OR

    logical_or
        -> logical_and
        | logical_or OR logical_and

### 27.2 Logical AND

    logical_and
        -> equality
        | logical_and AND equality

### 27.3 Equality

    equality
        -> relational
        | equality EQ relational
        | equality NEQ relational

### 27.4 Relational

    relational
        -> additive
        | relational LT additive
        | relational GT additive
        | relational LEQ additive
        | relational GEQ additive

### 27.5 Addition and Subtraction

    additive
        -> multiplicative
        | additive PLUS multiplicative
        | additive MINUS multiplicative

### 27.6 Multiplication, Division and Modulo

    multiplicative
        -> unary
        | multiplicative MUL unary
        | multiplicative DIV unary
        | multiplicative MOD unary

### 27.7 Unary Expressions

    unary
        -> postfix
        | prefix_update
        | PLUS unary
        | MINUS unary
        | NOT unary

    postfix
        -> primary
        | postfix_update

### 27.8 Primary Expressions

    primary
        -> literal
        | reference
        | call
        | LPAREN expression RPAREN

### 27.9 Literals

    literal
        -> INT_LITERAL
        | FLOAT_LITERAL
        | STRING_LITERAL
        | CHAR_LITERAL
        | TRUE
        | FALSE

## 28. Operator Precedence

Highest to lowest:

| Level | Operators | Associativity |
|---|---|---|
| 1 | Member access and calls | Restricted reference/call syntax |
| 2 | Postfix ++, -- | Reference only |
| 3 | Unary +, unary -, !, prefix ++, -- | Right |
| 4 | *, /, % | Left |
| 5 | +, - | Left |
| 6 | <, >, <=, >= | Left |
| 7 | ==, != | Left |
| 8 | && | Left |
| 9 | Logical OR | Left |

Precedence is encoded through separate
expression nonterminals.

Binary operators are left-associative.

Unary operators are right-associative.

Parentheses override normal precedence.

Assignments are excluded from general expressions. Update
expressions are restricted to mutable numeric references.

Logical AND and OR use short-circuit evaluation.

Short-circuit quadruple generation is implemented
during Phase II.

## 29. Syntax and Semantic Responsibilities

The parser accepts syntactically correct input
even when it contains semantic errors.

Example:

    int x;
    int y = x;

Syntax result: accepted.

Semantic result: usage of an uninitialized variable.

Example:

    UnknownClass obj;

Syntax result: accepted.

Semantic result: undeclared class.

Example:

    student.unknownMethod();

Syntax result: accepted.

Semantic result: undeclared object or method.

Example:

    int x = ;

Syntax result: rejected.

Semantic analysis is not required to identify
the missing expression.

## 30. Grammar Design Decisions

- Empty programs, blocks and classes are allowed.
- Empty statements are allowed.
- Ordinary functions are defined globally.
- Classes may be defined globally or inside blocks.
- Nested class definitions inside class bodies
  are not supported.
- Methods reuse function_definition.
- Class names remain ordinary identifiers.
- Constructors have no explicit return type.
- One object is declared per object declaration.
- One constant is declared per constant declaration.
- One attribute is declared per attribute declaration.
- Assignments are statements rather than expressions.
- Braces are mandatory for loop bodies; if and else also accept a single statement.
- Switch default sections appear last.
- Member access is limited to one dot.
- Object copying is not supported semantically.
- Function prototypes are not supported.
- Arrays and square brackets are excluded.

## 31. Parser Implementation Guidelines

The Bison parser uses:

    %skeleton "lalr1.cc"
    %require "3.8"
    %define api.namespace {compiler}
    %define api.parser.class {Parser}
    %define api.value.type variant
    %define api.token.constructor
    %define api.location.file none
    %define parse.error detailed
    %define parse.lac full
    %locations

The grammar uses %empty for empty productions.

The parser start symbol is program.

The lexer and parser use the token contract
defined in docs/tokens.md.

The implementation should have:

- Zero shift/reduce conflicts.
- Zero reduce/reduce conflicts.
- No unused grammar productions.
- Consistent source locations.
- Meaningful syntax error messages.

Grammar conflicts must be investigated and resolved
rather than hidden using %expect.

## 32. Phase II Extensions

Phase II will extend grammar productions with
semantic actions supporting:

- Symbol registration.
- Scope management.
- Type checking.
- Initialization checking.
- Function and method validation.
- Object creation.
- Attribute access.
- Constructor validation.
- Quadruple generation.
- Control-flow backpatching.

Semantic actions should preserve the documented
language syntax.

## 33. Validation Status

The complete grammar is implemented in src/parser.y.

The current grammar was verified using GNU Bison 3.8.2 and the team WSL Ubuntu toolchain.

| Metric | Result |
|---|---:|
| Nonterminals (excluding $accept) | 65 |
| Production alternatives (excluding $accept) | 161 |
| Generated LALR states | 292 |
| Shift/reduce conflicts | 0 |
| Reduce/reduce conflicts | 0 |
| Useless productions reported | 0 |
| Independent parser tests | 90/90 |
| Integrated end-to-end tests | 169/169 |
| Integration smoke tests | 2/2 |

All implemented grammar productions match this documented CFG.

The Makefile enforces strict grammar conflict verification.
The independent parser test suite is available in
tests/parser_tests.cpp and can be executed with:

    make test-parser

The complete integrated test suite can be executed with:

    make test-all

Expression precedence and associativity are encoded through
the grammar's nonterminal hierarchy. Individual reduction
traces have not yet been verified.

The grammar recognizes syntax only. Semantic validation,
scope management and quadruple generation remain Phase II work.

Any future grammar corrections must be reflected in this
document, the implementation and the relevant tests.
