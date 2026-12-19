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

%code requires {
    #include "symbol_table.hpp"

    #include <string>
    #include <vector>

    namespace compiler {
        struct VariableDeclarator {
            std::string name;
            bool initialized = false;
        };

        struct ParseContext {
            SymbolTable symbols;
            std::vector<std::string> semanticErrors;

            void declare(const std::string& name, VariableSymbol symbol)
            {
                if (!symbols.declareVariable(name, symbol)) {
                    semanticErrors.push_back(
                        "Semantic error at line " + std::to_string(symbol.declarationLine) +
                        ": duplicate declaration of '" + name + "'");
                }
            }
        };
    }
}

%parse-param { compiler::ParseContext& parseContext }

%code {
    #include <iostream>

    compiler::Parser::symbol_type yylex();
}

/* Scanner-control tokens (2) */
%token END 0 "end of file"
%token INVALID "invalid character"

/* Reserved keywords (23) */
%token INT_TYPE     "int"
%token FLOAT_TYPE   "float"
%token BOOL_TYPE    "bool"
%token STRING_TYPE  "string"
%token VOID_TYPE    "void"
%token CONST        "const"
%token IF           "if"
%token ELSE         "else"
%token WHILE        "while"
%token FOR          "for"
%token REPEAT       "repeat"
%token UNTIL        "until"
%token DO           "do"
%token SWITCH       "switch"
%token CASE         "case"
%token DEFAULT      "default"
%token BREAK        "break"
%token CONTINUE     "continue"
%token RETURN       "return"
%token TRUE         "true"
%token FALSE        "false"
%token CLASS        "class"
%token THIS         "this"

/* Identifiers and literals (4): original lexemes. */
%token <std::string> IDENTIFIER      "identifier"
%token <std::string> INT_LITERAL     "integer literal"
%token <std::string> FLOAT_LITERAL   "floating-point literal"
%token <std::string> STRING_LITERAL  "string literal"

/* Operators (23) and delimiters (7) */
%token PLUS           "+"
%token MINUS          "-"
%token MUL            "*"
%token DIV            "/"
%token MOD            "%"
%token LT             "<"
%token GT             ">"
%token LEQ            "<="
%token GEQ            ">="
%token EQ             "=="
%token NEQ            "!="
%token AND            "&&"
%token OR             "||"
%token NOT            "!"
%token ASSIGN         "="
%token PLUS_ASSIGN    "+="
%token MINUS_ASSIGN   "-="
%token MUL_ASSIGN     "*="
%token DIV_ASSIGN     "/="
%token MOD_ASSIGN     "%="
%token INC            "++"
%token DEC            "--"
%token DOT            "."
%token LPAREN         "("
%token RPAREN         ")"
%token LBRACE         "{"
%token RBRACE         "}"
%token SEMICOLON      ";"
%token COMMA          ","
%token COLON          ":"
%type <compiler::PrimitiveType> primitive_type declarators
%type <compiler::VariableDeclarator> declarator

%start program

%%

/* ============================================================
 * 1. Program structure
 * ============================================================ */

program:
      global_items
;

global_items:
      %empty
    | global_items global_item
;

global_item:
      block_item
    | function_definition
;

block_items:
      %empty
    | block_items block_item
;

block_item:
      declaration SEMICOLON
    | class_definition
    | statement
;


/* ============================================================
 * 2. Declarations and types
 * ============================================================ */

primitive_type:
      INT_TYPE    { $$ = compiler::PrimitiveType::Int; }
    | FLOAT_TYPE  { $$ = compiler::PrimitiveType::Float; }
    | BOOL_TYPE   { $$ = compiler::PrimitiveType::Bool; }
    | STRING_TYPE { $$ = compiler::PrimitiveType::String; }
;

declaration:
      primitive_declaration
    | constant_declaration
    | object_declaration
;

primitive_declaration:
      declarators
;

declarators:
      primitive_type declarator
      {
          parseContext.declare($2.name, {$1, @2.begin.line, $2.initialized});
          $$ = $1;
      }
    | declarators COMMA declarator
      {
          parseContext.declare($3.name, {$1, @3.begin.line, $3.initialized});
          $$ = $1;
      }
;

declarator:
      IDENTIFIER                   { $$ = {$1, false}; }
    | IDENTIFIER ASSIGN expression { $$ = {$1, true}; }
;

constant_declaration:
      CONST primitive_type IDENTIFIER ASSIGN expression
      {
          parseContext.declare(
              $3, {$2, @3.begin.line, true, false, compiler::SymbolKind::Constant});
      }
;

object_declaration:
      IDENTIFIER IDENTIFIER constructor_arguments_opt
;

constructor_arguments_opt:
      %empty
    | LPAREN arguments_opt RPAREN
;


/* ============================================================
 * 3. Functions and arguments
 * ============================================================ */

function_definition:
      primitive_type IDENTIFIER callable_tail
    | VOID_TYPE IDENTIFIER callable_tail
;

// Parameters and outermost body declarations share the callable's scope.
// Blocks nested inside the body still create their own scopes.
callable_tail:
      callable_open parameters_opt RPAREN LBRACE block_items RBRACE
      { parseContext.symbols.leaveScope(); }
;

callable_open:
      LPAREN { parseContext.symbols.enterScope(); }
;

parameters_opt:
      %empty
    | parameters
;

parameters:
      parameter
    | parameters COMMA parameter
;

parameter:
      primitive_type IDENTIFIER
      {
          parseContext.declare(
              $2, {$1, @2.begin.line, true, false, compiler::SymbolKind::Parameter});
      }
;

arguments_opt:
      %empty
    | arguments
;

arguments:
      expression
    | arguments COMMA expression
;


/* ============================================================
 * 4. Classes and constructors
 * ============================================================ */

class_definition:
      CLASS IDENTIFIER LBRACE class_members RBRACE SEMICOLON
;

class_members:
      %empty
    | class_members class_member
;

class_member:
      attribute_declaration SEMICOLON
    | function_definition
    | constructor_definition
;

attribute_declaration:
      primitive_type IDENTIFIER attribute_initializer_opt
;

attribute_initializer_opt:
      %empty
    | ASSIGN signed_literal
;

signed_literal:
      literal
    | PLUS INT_LITERAL
    | MINUS INT_LITERAL
    | PLUS FLOAT_LITERAL
    | MINUS FLOAT_LITERAL
;

constructor_definition:
      IDENTIFIER callable_tail
;


/* ============================================================
 * 5. References, calls, assignments and updates
 * ============================================================ */

reference:
      IDENTIFIER
    | IDENTIFIER DOT IDENTIFIER
    | THIS DOT IDENTIFIER
;

call:
      reference LPAREN arguments_opt RPAREN
;

assignment:
      reference assignment_operator expression
;

assignment_operator:
      ASSIGN
    | PLUS_ASSIGN
    | MINUS_ASSIGN
    | MUL_ASSIGN
    | DIV_ASSIGN
    | MOD_ASSIGN
;

update:
      reference INC
    | reference DEC
    | INC reference
    | DEC reference
;


/* ============================================================
 * 6. Statements and blocks
 * ============================================================ */

statement:
      assignment SEMICOLON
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
;

block:
      scope_open block_items RBRACE { parseContext.symbols.leaveScope(); }
;

scope_open:
      LBRACE { parseContext.symbols.enterScope(); }
;


/* ============================================================
 * 7. Conditional statements
 * ============================================================ */

if_statement:
      IF LPAREN expression RPAREN block else_opt
;

else_opt:
      %empty
    | ELSE block
    | ELSE if_statement
;


/* ============================================================
 * 8. Loops
 * ============================================================ */

while_statement:
      WHILE LPAREN expression RPAREN block
;

do_while_statement:
      DO block WHILE LPAREN expression RPAREN SEMICOLON
;

repeat_statement:
      REPEAT block UNTIL LPAREN expression RPAREN SEMICOLON
;

for_statement:
      for_scope_open for_init_opt SEMICOLON expression_opt
      SEMICOLON for_update_opt RPAREN block
      { parseContext.symbols.leaveScope(); }
;

for_scope_open:
      FOR LPAREN { parseContext.symbols.enterScope(); }
;

for_init_opt:
      %empty
    | primitive_declaration
    | assignment
;

expression_opt:
      %empty
    | expression
;

for_update_opt:
      %empty
    | assignment
    | update
;


/* ============================================================
 * 9. Switch statements
 * ============================================================ */

switch_statement:
      SWITCH LPAREN expression RPAREN scope_open case_sections default_opt RBRACE
      { parseContext.symbols.leaveScope(); }
;

case_sections:
      %empty
    | case_sections case_section
;

case_section:
      CASE signed_integer COLON block_items
;

signed_integer:
      INT_LITERAL
    | PLUS INT_LITERAL
    | MINUS INT_LITERAL
;

default_opt:
      %empty
    | DEFAULT COLON block_items
;


/* ============================================================
 * 10. Jump statements
 * ============================================================ */

break_statement:
      BREAK SEMICOLON
;

continue_statement:
      CONTINUE SEMICOLON
;

return_statement:
      RETURN expression_opt SEMICOLON
;


/* ============================================================
 * 11. Expressions (lowest to highest precedence)
 * ============================================================ */

expression:
      logical_or
;

logical_or:
      logical_and
    | logical_or OR logical_and
;

logical_and:
      equality
    | logical_and AND equality
;

equality:
      relational
    | equality EQ relational
    | equality NEQ relational
;

relational:
      additive
    | relational LT additive
    | relational GT additive
    | relational LEQ additive
    | relational GEQ additive
;

additive:
      multiplicative
    | additive PLUS multiplicative
    | additive MINUS multiplicative
;

multiplicative:
      unary
    | multiplicative MUL unary
    | multiplicative DIV unary
    | multiplicative MOD unary
;

unary:
      primary
    | PLUS unary
    | MINUS unary
    | NOT unary
;

primary:
      literal
    | reference
    | call
    | LPAREN expression RPAREN
;

literal:
      INT_LITERAL
    | FLOAT_LITERAL
    | STRING_LITERAL
    | TRUE
    | FALSE
;

%%

void compiler::Parser::error(const location_type& loc,
                             const std::string& message)
{
    std::cerr << "Syntax error at line "
              << loc.begin.line
              << ", column "
              << loc.begin.column
              << ": "
              << message
              << '\n';
}
