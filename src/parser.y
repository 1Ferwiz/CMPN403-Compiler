
%skeleton "lalr1.cc"
%require "3.8"

%define api.namespace {compiler}
%define api.parser.class {Parser}
%define api.value.type variant
%define api.token.constructor
%define parse.error detailed
%define parse.lac full

%code requires {
    #include <string>
}

%code {
    #include <iostream>

    compiler::Parser::symbol_type yylex();
}

%token END 0 "end of file"
%token INT "int"
%token <std::string> IDENTIFIER "identifier"
%token SEMICOLON ";"
%token INVALID "invalid character"

%start program

%%

program:
    declaration
;

declaration:
    INT IDENTIFIER SEMICOLON
    {
        std::cout << "Variable declaration: "
                  << $2 << '\n';
    }
;

%%

void compiler::Parser::error(const std::string& message)
{
    std::cerr << "Parser: " << message << '\n';
}