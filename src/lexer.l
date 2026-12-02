
%option noyywrap
%option noinput
%option nounput
%option nodefault

%{
    #include "parser.hpp"
    #include <string>

    #define YY_DECL compiler::Parser::symbol_type yylex()

    /* Current source location, shared by every token returned below.
     * Lines and columns are one-based. */
    static compiler::location loc;

    /* Runs before every rule action: start a new token at the end of
     * the previous one, then advance the column by the lexeme length. */
    #define YY_USER_ACTION  loc.step(); loc.columns(yyleng);
%}

%%

"int"                       {
                                return compiler::Parser::make_INT_TYPE(loc);
                            }

[a-zA-Z_][a-zA-Z0-9_]*       {
                                return compiler::Parser::make_IDENTIFIER(
                                    std::string(yytext, yyleng), loc
                                );
                            }

";"                         {
                                return compiler::Parser::make_SEMICOLON(loc);
                            }

[ \t\r\n]+                  {
                                /* Ignore whitespace, but keep the
                                 * line and column counters correct. */
                                loc.end = loc.begin;
                                for (int i = 0; i < yyleng; ++i)
                                {
                                    if (yytext[i] == '\n')
                                    {
                                        loc.lines(1);
                                    }
                                    else
                                    {
                                        loc.columns(1);
                                    }
                                }
                            }

<<EOF>>                     {
                                loc.step();
                                return compiler::Parser::make_END(loc);
                            }

.                           {
                                return compiler::Parser::make_INVALID(loc);
                            }

%%
