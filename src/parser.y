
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
    #include <string>
}

%code {
    #include <iostream>

    compiler::Parser::symbol_type yylex();
}

/* ---------------------------------------------------------------
 * Scanner-control tokens (2)
 * END is Bison token number 0.
 * ------------------------------------------------------------- */
%token END 0 "end of file"
%token INVALID "invalid character"

/* ---------------------------------------------------------------
 * Reserved keywords (23)
 * Boolean values are keyword tokens (TRUE / FALSE).
 * ------------------------------------------------------------- */
%token INT_TYPE    "int"
%token FLOAT_TYPE  "float"
%token BOOL_TYPE   "bool"
%token STRING_TYPE "string"
%token VOID_TYPE   "void"
%token CONST       "const"
%token IF          "if"
%token ELSE        "else"
%token WHILE       "while"
%token FOR         "for"
%token REPEAT      "repeat"
%token UNTIL       "until"
%token DO          "do"
%token SWITCH      "switch"
%token CASE        "case"
%token DEFAULT     "default"
%token BREAK       "break"
%token CONTINUE    "continue"
%token RETURN      "return"
%token TRUE        "true"
%token FALSE       "false"
%token CLASS       "class"
%token THIS        "this"

/* ---------------------------------------------------------------
 * Identifiers and literals (4)
 * These tokens carry the original lexeme as std::string.
 * ------------------------------------------------------------- */
%token <std::string> IDENTIFIER     "identifier"
%token <std::string> INT_LITERAL    "integer literal"
%token <std::string> FLOAT_LITERAL  "floating-point literal"
%token <std::string> STRING_LITERAL "string literal"

/* ---------------------------------------------------------------
 * Operators (23)
 * ------------------------------------------------------------- */
/* Arithmetic */
%token PLUS  "+"
%token MINUS "-"
%token MUL   "*"
%token DIV   "/"
%token MOD   "%"

/* Relational */
%token LT  "<"
%token GT  ">"
%token LEQ "<="
%token GEQ ">="

/* Equality */
%token EQ  "=="
%token NEQ "!="

/* Logical */
%token AND "&&"
%token OR  "||"
%token NOT "!"

/* Assignment */
%token ASSIGN       "="
%token PLUS_ASSIGN  "+="
%token MINUS_ASSIGN "-="
%token MUL_ASSIGN   "*="
%token DIV_ASSIGN   "/="
%token MOD_ASSIGN   "%="

/* Increment and decrement */
%token INC "++"
%token DEC "--"

/* Member access */
%token DOT "."

/* ---------------------------------------------------------------
 * Delimiters (7)
 * ------------------------------------------------------------- */
%token LPAREN    "("
%token RPAREN    ")"
%token LBRACE    "{"
%token RBRACE    "}"
%token SEMICOLON ";"
%token COMMA     ","
%token COLON     ":"

%start program

%%

/* ---------------------------------------------------------------
 * Temporary minimal grammar.
 * Kept only so the shared token interface can be built and tested.
 * It will be replaced by the full grammar from docs/grammar.md.
 * ------------------------------------------------------------- */

program:
    declaration
;

declaration:
    INT_TYPE IDENTIFIER SEMICOLON
    {
        std::cout << "Variable declaration: "
                  << $2 << '\n';
    }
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
