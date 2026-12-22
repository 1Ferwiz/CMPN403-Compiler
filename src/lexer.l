%option noyywrap
%option noinput
%option nounput
%option nodefault

%x COMMENT STRING STRING_ERROR CHARACTER

%{
    #include "parser.hpp"
    #include "diagnostics.hpp"

    #include <iostream>
    #include <string>

    namespace compiler {
        /* Lexical errors go to this collector when main installs one. */
        static DiagnosticCollector* lexer_sink = nullptr;

        void setLexerDiagnostics(DiagnosticCollector* sink)
        {
            lexer_sink = sink;
        }
    }

    #define YY_DECL compiler::Parser::symbol_type yylex()

    /* Current source location, shared by every token returned below.
     * Lines and columns are one-based. */
    static compiler::location loc;

    /* State retained while scanning a string or block comment. */
    static compiler::location string_location;
    static compiler::location comment_location;
    static std::string string_lexeme;
    static compiler::location character_location;
    static std::string character_lexeme;
    static std::string character_error;
    static int character_units;

    /* Advance the half-open Bison location for a matched lexeme. Treat
     * CRLF as one newline, and also support lone CR or LF line endings. */
    static void advance_location(const char* text, int length)
    {
        loc.step();

        for (int i = 0; i < length; ++i)
        {
            if (text[i] == '\r')
            {
                if (i + 1 < length && text[i + 1] == '\n')
                {
                    loc.columns(1);
                }
                else
                {
                    loc.lines(1);
                }
            }
            else if (text[i] == '\n')
            {
                loc.lines(1);
            }
            else
            {
                loc.columns(1);
            }
        }
    }

    #define YY_USER_ACTION advance_location(yytext, yyleng);

    static void report_lexical_error(const compiler::location& where,
                                     const std::string& code,
                                     const std::string& message)
    {
        if (compiler::lexer_sink != nullptr)
        {
            compiler::Span span{{where.begin.line, where.begin.column},
                                {where.end.line, where.end.column}};
            compiler::lexer_sink->error(compiler::Phase::Lexical, code, message, span);
            return;
        }

        std::cerr << "Lexical error at line " << where.begin.line
                  << ", column " << where.begin.column
                  << ": " << message << '\n';
    }
%}

%%

    /* Reserved keywords. Keep these before the identifier rule. */

"int"                       { return compiler::Parser::make_INT_TYPE(loc); }
"float"                     { return compiler::Parser::make_FLOAT_TYPE(loc); }
"bool"                      { return compiler::Parser::make_BOOL_TYPE(loc); }
"string"                    { return compiler::Parser::make_STRING_TYPE(loc); }
"char"                      { return compiler::Parser::make_CHAR_TYPE(loc); }
"void"                      { return compiler::Parser::make_VOID_TYPE(loc); }
"const"                     { return compiler::Parser::make_CONST(loc); }
"if"                        { return compiler::Parser::make_IF(loc); }
"else"                      { return compiler::Parser::make_ELSE(loc); }
"while"                     { return compiler::Parser::make_WHILE(loc); }
"for"                       { return compiler::Parser::make_FOR(loc); }
"repeat"                    { return compiler::Parser::make_REPEAT(loc); }
"until"                     { return compiler::Parser::make_UNTIL(loc); }
"do"                        { return compiler::Parser::make_DO(loc); }
"switch"                    { return compiler::Parser::make_SWITCH(loc); }
"case"                      { return compiler::Parser::make_CASE(loc); }
"default"                   { return compiler::Parser::make_DEFAULT(loc); }
"break"                     { return compiler::Parser::make_BREAK(loc); }
"continue"                  { return compiler::Parser::make_CONTINUE(loc); }
"return"                    { return compiler::Parser::make_RETURN(loc); }
"true"                      { return compiler::Parser::make_TRUE(loc); }
"false"                     { return compiler::Parser::make_FALSE(loc); }
"class"                     { return compiler::Parser::make_CLASS(loc); }
"this"                      { return compiler::Parser::make_THIS(loc); }

    /* Comments precede DIV so their opening slash is not tokenized alone. */
"//"[^\r\n]*               { /* Ignore through, but not including, newline. */ }
"/*"                        {
                                comment_location = loc;
                                BEGIN(COMMENT);
                            }

<COMMENT>"*/"               { BEGIN(INITIAL); }
<COMMENT>(\r\n|\r|\n)    { /* Location was advanced by YY_USER_ACTION. */ }
<COMMENT>[^*\r\n]+         { /* Ignore comment text. */ }
<COMMENT>"*"                { /* A star not followed by slash. */ }
<COMMENT><<EOF>>            {
                                report_lexical_error(comment_location, "unterminated-comment",
                                    "unterminated block comment");
                                BEGIN(INITIAL);
                                return compiler::Parser::make_INVALID(
                                    comment_location
                                );
                            }

    /* Strings retain their original spelling for later semantic analysis. */
\"                          {
                                string_location = loc;
                                string_lexeme.assign(yytext, yyleng);
                                BEGIN(STRING);
                            }

<STRING>\"                  {
                                string_lexeme.append(yytext, yyleng);
                                string_location.end = loc.end;
                                BEGIN(INITIAL);
                                return compiler::Parser::make_STRING_LITERAL(
                                    string_lexeme, string_location
                                );
                            }
<STRING>\\[nt\"\\]        { string_lexeme.append(yytext, yyleng); }
<STRING>[^\"\\\r\n]+      { string_lexeme.append(yytext, yyleng); }
<STRING>\\[^\r\n]         {
                                report_lexical_error(loc, "invalid-escape",
                                    "invalid escape sequence in string literal");
                                BEGIN(STRING_ERROR);
                                return compiler::Parser::make_INVALID(loc);
                            }
<STRING>\\                  {
                                report_lexical_error(string_location, "unterminated-string",
                                    "unterminated string literal");
                                BEGIN(STRING_ERROR);
                                return compiler::Parser::make_INVALID(
                                    string_location
                                );
                            }
<STRING>(\r\n|\r|\n)     {
                                report_lexical_error(string_location, "newline-in-string",
                                    "newline in string literal");
                                BEGIN(INITIAL);
                                return compiler::Parser::make_INVALID(loc);
                            }
<STRING><<EOF>>             {
                                report_lexical_error(string_location, "unterminated-string",
                                    "unterminated string literal");
                                BEGIN(INITIAL);
                                return compiler::Parser::make_INVALID(
                                    string_location
                                );
                            }

    /* Discard the remainder of a malformed string after reporting once. */
<STRING_ERROR>\"            { BEGIN(INITIAL); }
<STRING_ERROR>\\[^\r\n]  { /* Keep escaped quotes from closing the string. */ }
<STRING_ERROR>[^\"\\\r\n]+ { /* Discard malformed string contents. */ }
<STRING_ERROR>\\           { /* Discard a trailing escape marker. */ }
<STRING_ERROR>(\r\n|\r|\n) { BEGIN(INITIAL); }
<STRING_ERROR><<EOF>>      { BEGIN(INITIAL); return compiler::Parser::make_END(loc); }

    /* A character contains one printable ASCII byte or one supported escape. */
"'"                         {
                                character_location = loc;
                                character_lexeme = "'";
                                character_error.clear();
                                character_units = 0;
                                BEGIN(CHARACTER);
                            }
<CHARACTER>"'"              {
                                character_lexeme += "'";
                                character_location.end = loc.end;
                                BEGIN(INITIAL);
                                if (character_error.empty() && character_units != 1)
                                    character_error = "character literal must contain exactly one character";
                                if (!character_error.empty()) {
                                    report_lexical_error(character_location,
                                        "invalid-character-literal", character_error);
                                    return compiler::Parser::make_INVALID(character_location);
                                }
                                return compiler::Parser::make_CHAR_LITERAL(character_lexeme,
                                                                           character_location);
                            }
<CHARACTER>\\[ntr0'\\]      {
                                character_lexeme.append(yytext, yyleng);
                                ++character_units;
                            }
<CHARACTER>\\[^\r\n]        {
                                character_error = "invalid escape sequence in character literal";
                                ++character_units;
                            }
<CHARACTER>\\               { character_error = "invalid escape sequence in character literal"; }
<CHARACTER>[^'\\\r\n]       {
                                const unsigned char c = yytext[0];
                                if (c < 0x20 || c > 0x7e)
                                    character_error = "character literal requires a printable ASCII character or escape";
                                character_lexeme.append(yytext, yyleng);
                                ++character_units;
                            }
<CHARACTER>(\r\n|\r|\n)     {
                                character_location.end = loc.end;
                                report_lexical_error(character_location, "newline-in-character",
                                    "newline in character literal");
                                BEGIN(INITIAL);
                                return compiler::Parser::make_INVALID(character_location);
                            }
<CHARACTER><<EOF>>           {
                                character_location.end = loc.end;
                                report_lexical_error(character_location, "unterminated-character",
                                    "unterminated character literal");
                                BEGIN(INITIAL);
                                return compiler::Parser::make_INVALID(character_location);
                            }

    /* Identifiers and numeric literals. */
[a-zA-Z_][a-zA-Z0-9_]*     {
                                return compiler::Parser::make_IDENTIFIER(
                                    std::string(yytext, yyleng), loc
                                );
                            }

[0-9]+\.[0-9]+             {
                                return compiler::Parser::make_FLOAT_LITERAL(
                                    std::string(yytext, yyleng), loc
                                );
                            }
[0-9]+                      {
                                return compiler::Parser::make_INT_LITERAL(
                                    std::string(yytext, yyleng), loc
                                );
                            }

    /* Multi-character operators precede their single-character prefixes. */
"<="                        { return compiler::Parser::make_LEQ(loc); }
">="                        { return compiler::Parser::make_GEQ(loc); }
"=="                        { return compiler::Parser::make_EQ(loc); }
"!="                        { return compiler::Parser::make_NEQ(loc); }
"&&"                        { return compiler::Parser::make_AND(loc); }
"||"                        { return compiler::Parser::make_OR(loc); }
"+="                        { return compiler::Parser::make_PLUS_ASSIGN(loc); }
"-="                        { return compiler::Parser::make_MINUS_ASSIGN(loc); }
"*="                        { return compiler::Parser::make_MUL_ASSIGN(loc); }
"/="                        { return compiler::Parser::make_DIV_ASSIGN(loc); }
"%="                        { return compiler::Parser::make_MOD_ASSIGN(loc); }
"++"                        { return compiler::Parser::make_INC(loc); }
"--"                        { return compiler::Parser::make_DEC(loc); }

"+"                         { return compiler::Parser::make_PLUS(loc); }
"-"                         { return compiler::Parser::make_MINUS(loc); }
"*"                         { return compiler::Parser::make_MUL(loc); }
"/"                         { return compiler::Parser::make_DIV(loc); }
"%"                         { return compiler::Parser::make_MOD(loc); }
"<"                         { return compiler::Parser::make_LT(loc); }
">"                         { return compiler::Parser::make_GT(loc); }
"!"                         { return compiler::Parser::make_NOT(loc); }
"="                         { return compiler::Parser::make_ASSIGN(loc); }
"."                         { return compiler::Parser::make_DOT(loc); }

    /* Delimiters. */
"("                         { return compiler::Parser::make_LPAREN(loc); }
")"                         { return compiler::Parser::make_RPAREN(loc); }
"{"                         { return compiler::Parser::make_LBRACE(loc); }
"}"                         { return compiler::Parser::make_RBRACE(loc); }
";"                         { return compiler::Parser::make_SEMICOLON(loc); }
","                         { return compiler::Parser::make_COMMA(loc); }
":"                         { return compiler::Parser::make_COLON(loc); }

[ \t\r\n]+                  { /* Ignore whitespace; locations still advance. */ }

<<EOF>>                     {
                                loc.step();
                                return compiler::Parser::make_END(loc);
                            }

.                           {
                                report_lexical_error(loc, "unsupported-character",
                                    std::string("unsupported character '")
                                        + yytext[0] + "'");
                                return compiler::Parser::make_INVALID(loc);
                            }

%%
