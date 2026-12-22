
# CoreLang - Language Specification

Version: 1.0
Status: Phase I lexical and syntax analysis implemented and tested
Course: CMP(N)403 - Languages and Compilers

## 1. Introduction

CoreLang is a lightweight, statically typed programming language
supporting procedural and object-oriented programming.

Its syntax is inspired by C++ while deliberately excluding
unnecessary language complexity.

CoreLang source files use the `.core` extension.

The compiler is implemented using C++17, Flex and GNU Bison.

Phase I implements the documented lexical and syntactic rules.
Behavioral rules involving types, scopes, initialization,
object instances and execution describe the intended language
semantics to be implemented during Phase II.

## 2. General Language Rules

- CoreLang is case-sensitive.
- Statements generally terminate with a semicolon.
- Blocks are enclosed in curly braces.
- Variables must be declared before use.
- Variable types are explicitly declared.
- Global executable statements are supported.
- A main function is not required.
- Nested lexical scopes are supported.
- Loop bodies require curly braces. An if or else body may be a single statement or a block.

## 3. Data Types

| Type | Description |
|---|---|
| int | Signed integer |
| float | Floating-point number |
| bool | Boolean value |
| string | Text string |
| char | Single ASCII character |
| void | Absence of a function return value |

User-defined class names are supported as object types.

The void type is restricted to function and method return types.

Object copying, object-valued parameters and object-valued
return types are outside the initial language scope.

## 4. Reserved Keywords

CoreLang reserves the following 24 keywords:

    int float bool string char void
    const
    if else
    while for repeat until do
    switch case default
    break continue return
    true false
    class this

Reserved keywords cannot be used as identifiers.

## 5. Identifiers

Identifiers are used for variables, constants, functions,
classes, attributes, methods and objects.

Identifier pattern:

    [a-zA-Z_][a-zA-Z0-9_]*

Valid examples:

    student
    Student
    student1
    _count
    MAX_SIZE

Identifiers are case-sensitive.

Class names are recognized lexically as ordinary identifiers.

## 6. Literals

### Integer Literals

Pattern:

    [0-9]+

Examples:

    0
    25
    100

### Floating-Point Literals

Pattern:

    [0-9]+\.[0-9]+

Examples:

    0.5
    3.14
    12.0

Scientific notation is not supported initially.

### Boolean Literals

    true
    false

### String Literals

Strings are enclosed in double quotes.

Supported escape sequences:

    \n    Newline
    \t    Tab
    \"    Double quote
    \\    Backslash

### Character Literals

Characters use single quotes and contain exactly one printable ASCII
character or one escape (\n, \t, \r, \0, \', \\). Empty literals,
multiple characters, unsupported escapes and raw control or non-ASCII
bytes are rejected. Character values are distinct from strings and
numbers.

Negative numeric values are represented using unary minus,
rather than including the sign in the numeric token.

## 7. Comments and Whitespace

Single-line comments:

    // Comment

Multi-line comments:

    /* Comment
       continued */

Nested multi-line comments are not supported.

Whitespace is ignored except when tracking source locations.

Unterminated strings, unterminated comments and unknown
characters must produce lexical errors.

## 8. Operators

### Arithmetic

    + - * / %

### Relational

    < > <= >=

### Equality

    == !=

### Logical

    && || !

### Assignment

    = += -= *= /= %=

### Increment and Decrement

    ++ --

### Member Access

    .

### Operator Precedence

Highest to lowest:

| Level | Operators | Associativity |
|---|---|---|
| 1 | Member access and calls | Left |
| 2 | Postfix ++, -- | Reference only |
| 3 | Unary +, unary -, !, prefix ++, -- | Right |
| 4 | *, /, % | Left |
| 5 | +, - | Left |
| 6 | <, >, <=, >= | Left |
| 7 | ==, != | Left |
| 8 | && | Left |
| 9 | Logical OR | Left |

Parentheses override normal operator precedence.

Assignments are statements and may appear in appropriate for-loop
clauses. Chained assignments remain unsupported.

Increment/decrement can also occur in expressions. Both prefix and
postfix forms read and modify a mutable int or float variable or field.
Prefix returns the new value and postfix returns the old value.
Expressions and call arguments are evaluated left to right.

Logical AND and OR use short-circuit evaluation.

## 9. Variable Declarations

Examples:

    int x;
    int y = 10;
    float price = 12.5;
    bool active = true;
    string name = "CoreLang";

Multiple declarations of the same primitive type are allowed:

    int a, b, c;
    int x = 1, y = 2, z;

Ordinary variables without an initializer remain uninitialized.

## 10. Constant Declarations

Examples:

    const int MAX = 100;
    const float PI = 3.14;
    const bool DEBUG = true;

Constants must have an initializer.

Constants cannot be modified after declaration.

## 11. Assignment Statements

Examples:

    x = 10;
    x = y + 5;
    x += 2;
    x *= 4;

Standalone increment/decrement statements:

    x++;
    ++x;
    x--;
    --x;

Assignment targets may be variables or object attributes.

## 12. Conditional Statements

CoreLang supports if, if-else and else-if statements.

Example:

    if (x > 0) {
        result = 1;
    } else if (x == 0) {
        result = 0;
    } else {
        result = -1;
    }

The condition must evaluate to bool.

A single statement may appear without braces, such as `if (x > 0) x--;`.
An `else` belongs to the nearest unmatched `if`. A declaration or multiple
statements still require a block. For example, `if (++i >= 7) break;` is
valid inside a loop.

## 13. While Loops

Example:

    while (x > 0) {
        x--;
    }

The condition is evaluated before each iteration.
### 13.1 Do-While Loops

Example:

    do {
        x++;
    } while (x < 10);

The body executes at least once.

The condition is evaluated after each iteration.

The loop continues while the condition evaluates to true.

The condition must have type bool.

Do-while is an additional CoreLang feature beyond the
mandatory project requirements.
## 14. Repeat-Until Loops

Example:

    repeat {
        x++;
    } until (x == 10);

The body executes at least once.

The loop terminates when the condition becomes true.

## 15. For Loops

Example:

    for (int i = 0; i < 10; i++) {
        sum += i;
    }

A previously declared variable may also be used:

    for (i = 0; i < 10; i += 2) {
        sum += i;
    }

Initialization, condition and update clauses may be omitted.

An omitted condition represents true.

Variables declared in the initialization clause are scoped
to the for loop.

## 16. Switch Statements

Example:

    switch (choice) {
        case 1:
            result = 10;
            break;

        case 2:
            result = 20;
            break;

        default:
            result = 0;
    }

Rules:

- The controlling expression must have type int.
- Case labels must be signed integer literals.
- Duplicate case values are prohibited.
- At most one default section is allowed.
- The default section, if present, appears last.
- Break exits the switch.
- Execution falls through when break is omitted.

## 17. Break and Continue

Break exits the nearest enclosing loop or switch.

Continue advances the nearest enclosing loop to its next
iteration step.

Break outside a loop or switch is a semantic error.

Continue outside a loop is a semantic error.

## 18. Blocks and Scopes

Example:

    int x = 10;

    {
        int x = 20;

        {
            int y = x + 5;
        }
    }

Rules:

- Each block introduces a lexical scope.
- Variable declarations are permitted inside blocks.
- Variables may be declared at the beginning of blocks
  or between statements.
- Duplicate declarations in the same scope are prohibited.
- Shadowing outer-scope declarations is permitted.
- Name lookup starts in the current scope and continues
  through enclosing scopes.
- Local declarations are inaccessible outside their scope.

## 19. Functions

Example:

    int add(int a, int b) {
        return a + b;
    }

    void reset() {
        return;
    }

    int result = add(5, 3);

Rules:

- Functions have explicitly declared return types.
- Functions may have zero or more typed parameters.
- Parameters are local to the function.
- Arguments must match the required-to-total parameter count range and compatible types.
- Non-void functions must return compatible values.
- Void functions cannot return a value.
- Recursive function calls are supported.
- Nested function calls are supported.
- Functions must be declared before being called.
- Function declarations are global.
- Function overloading is not supported.
- Function prototypes are not supported.

### Default arguments

Trailing parameters may declare defaults, for example:

    int add(int a, int b = 10, int c = 20) {
        return a + b + c;
    }

    int x = add(1, 2, 3);
    int y = add(1, 2);
    int z = add(1);

Required parameters must precede optional parameters. Defaults are
validated at declaration time and may contain literals and pure operators
only. References (including parameter and object names), function calls,
and increment/decrement are prohibited in default expressions. Existing
type compatibility and int-to-float widening rules apply. At a call site,
the explicitly supplied arguments are evaluated left to right, followed
by any omitted defaults. Methods and constructors use the same rules.

## 20. Classes

Example:

    class Student {
        string name;
        int grade;

        void setGrade(int value) {
            this.grade = value;
        }

        int getGrade() {
            return this.grade;
        }
    };

Rules:

- A class has a unique name within its declaring scope.
- Classes may be declared globally or inside blocks.
- A class may contain attributes and methods.
- All members are publicly accessible.
- Attributes have primitive data types.
- Duplicate member names are prohibited.
- A class declaration ends with a semicolon.
- Inheritance and polymorphism are not supported.
- Static members and access modifiers are not supported.
- Nested class declarations inside class bodies are not
  supported.

## 21. Class Attributes

Example:

    class Car {
        string brand;
        int speed;
        bool running;
    };

Each object instance has independent attribute values.

Default attribute values:

| Type | Default |
|---|---|
| int | 0 |
| float | 0.0 |
| bool | false |
| string | Empty string |
| char | '\0' |

Attributes may optionally have constant literal initializers.

Examples:

    int speed = 10;
    bool running = false;

## 22. Object Declaration and Instantiation

Objects are created directly through declarations.

Examples:

    Student s;
    Student s();
    Student s(90);

The class must be declared before object instantiation.

Objects are instantiated automatically at declaration.

CoreLang does not use the new or delete keywords.

Physical heap allocation and memory management are outside
the scope of the compiler.

## 23. Member Access

Object attributes are accessed using the dot operator.

Examples:

    student.grade = 90;

    int result = student.grade;

    student.grade += 5;

The object and attribute must exist.

Attribute assignments must respect type compatibility.

Member access is restricted initially to a single object
and member name.

Nested object member chains are not supported.

## 24. Class Methods

Example:

    class Calculator {
        int add(int a, int b) {
            return a + b;
        }
    };

    Calculator calc;

    int result = calc.add(5, 3);

Methods follow the same parameter and return type rules
as ordinary functions.

Methods belong to their declaring class.

Methods are invoked through object instances.

Method overloading is not supported.

## 25. The this Keyword

The this keyword refers to the current object inside
a method or constructor.

Example:

    class Student {
        int grade;

        void setGrade(int grade) {
            this.grade = grade;
        }
    };

Unqualified attribute access is also supported:

    void setGrade(int value) {
        grade = value;
    }

Local variables and parameters take precedence over
unqualified attribute names.

The this keyword explicitly selects a member of the
current object.

Using this outside a method or constructor is a
semantic error.

The this keyword cannot be reassigned.

## 26. Constructors - Syntax Implemented, Semantics Planned Bonus

Example:

    class Student {
        string name;
        int grade;

        Student(string name, int grade) {
            this.name = name;
            this.grade = grade;
        }
    };

    Student s("John", 95);

Rules:

- Constructor names must match their class names.
- Constructors do not declare a return type.
- A class may define at most one constructor.
- Constructors may have zero or more parameters.
- Constructor arguments must match parameter types and the allowed
  count range, including any trailing default parameters.
- Constructor overloading is not supported.
- A class without an explicit constructor supports
  implicit zero-argument construction.
- A class with an explicit constructor must be
  instantiated with compatible arguments.
- Constructors cannot return a value.

## 27. Type Compatibility

CoreLang uses static typing.

Assignments require compatible data types.

Implicit int-to-float conversion is a planned bonus.

Implicit float-to-int conversion is not supported.

Boolean and character values are distinct from numeric values.

Characters may be assigned to characters and compared to characters
using equality and ASCII ordering. Character arithmetic and implicit
character conversions are unsupported.

Arithmetic operations require numeric operands.

Modulo requires integer operands.

Logical operations require boolean operands.

Conditions must evaluate to bool.

String concatenation is not supported initially.

## 28. Required Semantic Checks

Phase II will implement:

1. Duplicate variable declarations.
2. Incorrect variable usage based on type.
3. Usage of variables before initialization.
4. Detection of unused variables.
5. Duplicate class declarations in the same scope.
6. Usage of undeclared classes and objects.
7. Access to undeclared attributes or methods.
8. Type compatibility of attribute assignments.
9. Method argument count and type validation.

Additional planned semantic checks:

- Assignment to constants.
- Undeclared variable and function usage.
- Invalid function arguments.
- Invalid return statements.
- Invalid break and continue statements.
- Duplicate switch case values.
- Duplicate class members.
- Invalid usage of this.
- Constructor name and argument validation.

Unused variables will be reported as semantic warnings.

## 29. Compiler Diagnostics

The compiler will distinguish:

- Lexical errors.
- Syntax errors.
- Semantic errors.
- Semantic warnings.

Diagnostics should include line and column information.

Valid programs must not produce lexical or syntax errors.

Phase I has implemented the lexer, parser and location-aware lexical and syntax diagnostics.

Phase II extends error handling and implements semantic
analysis.

## 30. Intermediate Representation

Phase II will generate quadruples using the format:

    (operator, argument1, argument2, result)

The intermediate representation will support:

- Arithmetic and logical operations.
- Variable assignments.
- Conditional and unconditional jumps.
- Function calls and returns.
- Class and object operations.
- Attribute access and modification.
- Method invocation.
- Constructor invocation.
- Type conversion operations where supported.

The complete quadruple instruction set will be documented
during Phase II.

## 31. Features Outside the Language Scope

CoreLang deliberately excludes:

- Pointers.
- Explicit memory allocation.
- Arrays.
- Inheritance.
- Polymorphism.
- Templates.
- Function and method overloading.
- Operator overloading.
- Exception handling.
- Interfaces and abstract classes.
- External libraries and imports.

These features are not required by the university project.

## 32. Compiler Outputs

The completed compiler will accept a CoreLang source file
and produce:

1. Corresponding quadruples.
2. Syntax errors.
3. Semantic errors and warnings.
4. The symbol table.

Lexical diagnostics will also be reported.

## 33. Implementation Phases

### Phase I - Completed

- [x] Finalize language specification.
- [x] Define the complete token set.
- [x] Design the context-free grammar.
- [x] Implement the Flex lexer.
- [x] Implement the Bison parser.
- [x] Integrate the lexer and parser.
- [x] Test valid and invalid source programs.
- [x] Verify zero grammar conflicts.

All 212 automated Phase I tests passed on December 2, 2026.
This validates the tested lexical and syntactic behavior,
not runtime execution or semantic correctness.

### Phase II

- Implement symbol table and scope management.
- Implement semantic analysis.
- Implement quadruple generation.
- Complete error handling.
- Implement selected bonus features.
- Complete testing and documentation.
