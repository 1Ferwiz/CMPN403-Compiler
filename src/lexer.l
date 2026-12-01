
%option noyywrap
%option noinput
%option nounput
%option nodefault

%{
    #include "parser.hpp"
    #include <string>

    #define YY_DECL compiler::Parser::symbol_type yylex()
%}

%%

"int"                       {
                                return compiler::Parser::make_INT();
                            }

[a-zA-Z_][a-zA-Z0-9_]*       {
                                return compiler::Parser::make_IDENTIFIER(
                                    std::string(yytext, yyleng)
                                );
                            }

";"                         {
                                return compiler::Parser::make_SEMICOLON();
                            }

[ \t\r\n]+                  {
                                /* Ignore whitespace. */
                            }

<<EOF>>                     {
                                return compiler::Parser::make_END();
                            }

.                           {
                                return compiler::Parser::make_INVALID();
                            }

%%
