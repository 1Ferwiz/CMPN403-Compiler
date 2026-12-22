// Independent parser tests: link generated parser.cpp, not lexer.cpp or main.cpp.
#include "parser.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <stdexcept>

namespace {
std::vector<std::string> tokens;
std::size_t cursor = 0;
}

compiler::Parser::symbol_type yylex()
{
    compiler::location loc;
    loc.columns(static_cast<int>(cursor));
    loc.step();
    if (cursor == tokens.size()) return compiler::Parser::make_END(loc);
    const std::string& token = tokens[cursor++];
    loc.columns(1);
    if (token == "INVALID") return compiler::Parser::make_INVALID(loc);
    if (token == "INT_TYPE") return compiler::Parser::make_INT_TYPE(loc);
    if (token == "FLOAT_TYPE") return compiler::Parser::make_FLOAT_TYPE(loc);
    if (token == "BOOL_TYPE") return compiler::Parser::make_BOOL_TYPE(loc);
    if (token == "STRING_TYPE") return compiler::Parser::make_STRING_TYPE(loc);
    if (token == "CHAR_TYPE") return compiler::Parser::make_CHAR_TYPE(loc);
    if (token == "VOID_TYPE") return compiler::Parser::make_VOID_TYPE(loc);
    if (token == "CONST") return compiler::Parser::make_CONST(loc);
    if (token == "IF") return compiler::Parser::make_IF(loc);
    if (token == "ELSE") return compiler::Parser::make_ELSE(loc);
    if (token == "WHILE") return compiler::Parser::make_WHILE(loc);
    if (token == "FOR") return compiler::Parser::make_FOR(loc);
    if (token == "REPEAT") return compiler::Parser::make_REPEAT(loc);
    if (token == "UNTIL") return compiler::Parser::make_UNTIL(loc);
    if (token == "DO") return compiler::Parser::make_DO(loc);
    if (token == "SWITCH") return compiler::Parser::make_SWITCH(loc);
    if (token == "CASE") return compiler::Parser::make_CASE(loc);
    if (token == "DEFAULT") return compiler::Parser::make_DEFAULT(loc);
    if (token == "BREAK") return compiler::Parser::make_BREAK(loc);
    if (token == "CONTINUE") return compiler::Parser::make_CONTINUE(loc);
    if (token == "RETURN") return compiler::Parser::make_RETURN(loc);
    if (token == "TRUE") return compiler::Parser::make_TRUE(loc);
    if (token == "FALSE") return compiler::Parser::make_FALSE(loc);
    if (token == "CLASS") return compiler::Parser::make_CLASS(loc);
    if (token == "THIS") return compiler::Parser::make_THIS(loc);
    if (token == "IDENTIFIER") return compiler::Parser::make_IDENTIFIER("sample", loc);
    if (token == "INT_LITERAL") return compiler::Parser::make_INT_LITERAL("sample", loc);
    if (token == "FLOAT_LITERAL") return compiler::Parser::make_FLOAT_LITERAL("sample", loc);
    if (token == "STRING_LITERAL") return compiler::Parser::make_STRING_LITERAL("sample", loc);
    if (token == "CHAR_LITERAL") return compiler::Parser::make_CHAR_LITERAL("'A'", loc);
    if (token == "PLUS") return compiler::Parser::make_PLUS(loc);
    if (token == "MINUS") return compiler::Parser::make_MINUS(loc);
    if (token == "MUL") return compiler::Parser::make_MUL(loc);
    if (token == "DIV") return compiler::Parser::make_DIV(loc);
    if (token == "MOD") return compiler::Parser::make_MOD(loc);
    if (token == "LT") return compiler::Parser::make_LT(loc);
    if (token == "GT") return compiler::Parser::make_GT(loc);
    if (token == "LEQ") return compiler::Parser::make_LEQ(loc);
    if (token == "GEQ") return compiler::Parser::make_GEQ(loc);
    if (token == "EQ") return compiler::Parser::make_EQ(loc);
    if (token == "NEQ") return compiler::Parser::make_NEQ(loc);
    if (token == "AND") return compiler::Parser::make_AND(loc);
    if (token == "OR") return compiler::Parser::make_OR(loc);
    if (token == "NOT") return compiler::Parser::make_NOT(loc);
    if (token == "ASSIGN") return compiler::Parser::make_ASSIGN(loc);
    if (token == "PLUS_ASSIGN") return compiler::Parser::make_PLUS_ASSIGN(loc);
    if (token == "MINUS_ASSIGN") return compiler::Parser::make_MINUS_ASSIGN(loc);
    if (token == "MUL_ASSIGN") return compiler::Parser::make_MUL_ASSIGN(loc);
    if (token == "DIV_ASSIGN") return compiler::Parser::make_DIV_ASSIGN(loc);
    if (token == "MOD_ASSIGN") return compiler::Parser::make_MOD_ASSIGN(loc);
    if (token == "INC") return compiler::Parser::make_INC(loc);
    if (token == "DEC") return compiler::Parser::make_DEC(loc);
    if (token == "DOT") return compiler::Parser::make_DOT(loc);
    if (token == "LPAREN") return compiler::Parser::make_LPAREN(loc);
    if (token == "RPAREN") return compiler::Parser::make_RPAREN(loc);
    if (token == "LBRACE") return compiler::Parser::make_LBRACE(loc);
    if (token == "RBRACE") return compiler::Parser::make_RBRACE(loc);
    if (token == "SEMICOLON") return compiler::Parser::make_SEMICOLON(loc);
    if (token == "COMMA") return compiler::Parser::make_COMMA(loc);
    if (token == "COLON") return compiler::Parser::make_COLON(loc);
    throw std::runtime_error("Unknown test token: " + token);
}

struct Test { const char* name; bool valid; const char* sequence; };

int main()
{
    const Test tests[] = {
        {"empty", true, "" },
        {"single", true, "INT_TYPE IDENTIFIER SEMICOLON" },
        {"character declaration", true, "CHAR_TYPE IDENTIFIER ASSIGN CHAR_LITERAL SEMICOLON" },
        {"character signature", true, "CHAR_TYPE IDENTIFIER LPAREN CHAR_TYPE IDENTIFIER RPAREN LBRACE RETURN IDENTIFIER SEMICOLON RBRACE" },
        {"default parameters", true, "INT_TYPE IDENTIFIER LPAREN INT_TYPE IDENTIFIER COMMA INT_TYPE IDENTIFIER ASSIGN INT_LITERAL PLUS INT_LITERAL RPAREN LBRACE RETURN IDENTIFIER SEMICOLON RBRACE" },
        {"missing default expression", false, "INT_TYPE IDENTIFIER LPAREN INT_TYPE IDENTIFIER ASSIGN RPAREN LBRACE RBRACE" },
        {"multiple", true, "INT_TYPE IDENTIFIER SEMICOLON FLOAT_TYPE IDENTIFIER ASSIGN FLOAT_LITERAL SEMICOLON BOOL_TYPE IDENTIFIER ASSIGN TRUE SEMICOLON STRING_TYPE IDENTIFIER ASSIGN STRING_LITERAL SEMICOLON" },
        {"multi-declarator", true, "INT_TYPE IDENTIFIER COMMA IDENTIFIER ASSIGN INT_LITERAL COMMA IDENTIFIER SEMICOLON" },
        {"constants", true, "CONST INT_TYPE IDENTIFIER ASSIGN INT_LITERAL SEMICOLON CONST BOOL_TYPE IDENTIFIER ASSIGN FALSE SEMICOLON" },
        {"nested blocks", true, "LBRACE INT_TYPE IDENTIFIER SEMICOLON LBRACE INT_TYPE IDENTIFIER ASSIGN INT_LITERAL SEMICOLON RBRACE IDENTIFIER ASSIGN INT_LITERAL SEMICOLON RBRACE" },
        {"empty statement", true, "SEMICOLON LBRACE RBRACE" },
        {"arithmetic", true, "INT_TYPE IDENTIFIER ASSIGN INT_LITERAL PLUS INT_LITERAL MUL INT_LITERAL MINUS INT_LITERAL DIV INT_LITERAL MOD INT_LITERAL SEMICOLON" },
        {"unary", true, "INT_TYPE IDENTIFIER ASSIGN MINUS MINUS PLUS INT_LITERAL SEMICOLON BOOL_TYPE IDENTIFIER ASSIGN NOT NOT TRUE SEMICOLON" },
        {"logical", true, "BOOL_TYPE IDENTIFIER ASSIGN INT_LITERAL LT INT_LITERAL AND INT_LITERAL GEQ INT_LITERAL OR INT_LITERAL NEQ INT_LITERAL AND INT_LITERAL EQ INT_LITERAL SEMICOLON" },
        {"relational", true, "BOOL_TYPE IDENTIFIER ASSIGN IDENTIFIER LEQ IDENTIFIER OR IDENTIFIER GT IDENTIFIER SEMICOLON" },
        {"assignments", true, "IDENTIFIER ASSIGN INT_LITERAL SEMICOLON IDENTIFIER PLUS_ASSIGN INT_LITERAL SEMICOLON IDENTIFIER MINUS_ASSIGN INT_LITERAL SEMICOLON IDENTIFIER MUL_ASSIGN INT_LITERAL SEMICOLON IDENTIFIER DIV_ASSIGN INT_LITERAL SEMICOLON IDENTIFIER MOD_ASSIGN INT_LITERAL SEMICOLON" },
        {"updates", true, "IDENTIFIER INC SEMICOLON IDENTIFIER DEC SEMICOLON INC IDENTIFIER SEMICOLON DEC IDENTIFIER SEMICOLON" },
        {"if", true, "IF LPAREN IDENTIFIER GT INT_LITERAL RPAREN LBRACE RBRACE" },
        {"else if", true, "IF LPAREN IDENTIFIER RPAREN LBRACE RBRACE ELSE IF LPAREN IDENTIFIER RPAREN LBRACE RBRACE ELSE LBRACE RBRACE" },
        {"while", true, "WHILE LPAREN IDENTIFIER GT INT_LITERAL RPAREN LBRACE IDENTIFIER DEC SEMICOLON CONTINUE SEMICOLON RBRACE" },
        {"do while", true, "DO LBRACE IDENTIFIER INC SEMICOLON RBRACE WHILE LPAREN IDENTIFIER LT INT_LITERAL RPAREN SEMICOLON" },
        {"repeat", true, "REPEAT LBRACE IDENTIFIER INC SEMICOLON RBRACE UNTIL LPAREN IDENTIFIER EQ INT_LITERAL RPAREN SEMICOLON" },
        {"for declaration", true, "FOR LPAREN INT_TYPE IDENTIFIER ASSIGN INT_LITERAL SEMICOLON IDENTIFIER LT INT_LITERAL SEMICOLON IDENTIFIER INC RPAREN LBRACE IDENTIFIER PLUS_ASSIGN IDENTIFIER SEMICOLON RBRACE" },
        {"for assignment", true, "FOR LPAREN IDENTIFIER ASSIGN INT_LITERAL SEMICOLON IDENTIFIER LT INT_LITERAL SEMICOLON IDENTIFIER PLUS_ASSIGN INT_LITERAL RPAREN LBRACE RBRACE" },
        {"for empty", true, "FOR LPAREN SEMICOLON SEMICOLON RPAREN LBRACE BREAK SEMICOLON RBRACE" },
        {"switch", true, "SWITCH LPAREN IDENTIFIER RPAREN LBRACE CASE INT_LITERAL COLON CASE MINUS INT_LITERAL COLON IDENTIFIER ASSIGN INT_LITERAL SEMICOLON BREAK SEMICOLON CASE PLUS INT_LITERAL COLON LBRACE RBRACE DEFAULT COLON IDENTIFIER ASSIGN INT_LITERAL SEMICOLON RBRACE" },
        {"empty switch", true, "SWITCH LPAREN IDENTIFIER RPAREN LBRACE RBRACE" },
        {"default only", true, "SWITCH LPAREN IDENTIFIER RPAREN LBRACE DEFAULT COLON SEMICOLON RBRACE" },
        {"functions", true, "INT_TYPE IDENTIFIER LPAREN INT_TYPE IDENTIFIER COMMA INT_TYPE IDENTIFIER RPAREN LBRACE RETURN IDENTIFIER PLUS IDENTIFIER SEMICOLON RBRACE VOID_TYPE IDENTIFIER LPAREN RPAREN LBRACE RETURN SEMICOLON RBRACE" },
        {"nested calls", true, "INT_TYPE IDENTIFIER ASSIGN IDENTIFIER LPAREN IDENTIFIER LPAREN INT_LITERAL RPAREN COMMA IDENTIFIER LPAREN INT_LITERAL RPAREN RPAREN SEMICOLON IDENTIFIER LPAREN RPAREN SEMICOLON" },
        {"empty class", true, "CLASS IDENTIFIER LBRACE RBRACE SEMICOLON" },
        {"attributes", true, "CLASS IDENTIFIER LBRACE INT_TYPE IDENTIFIER SEMICOLON FLOAT_TYPE IDENTIFIER ASSIGN MINUS FLOAT_LITERAL SEMICOLON INT_TYPE IDENTIFIER ASSIGN PLUS INT_LITERAL SEMICOLON BOOL_TYPE IDENTIFIER ASSIGN FALSE SEMICOLON STRING_TYPE IDENTIFIER ASSIGN STRING_LITERAL SEMICOLON RBRACE SEMICOLON" },
        {"methods", true, "CLASS IDENTIFIER LBRACE VOID_TYPE IDENTIFIER LPAREN INT_TYPE IDENTIFIER RPAREN LBRACE THIS DOT IDENTIFIER ASSIGN IDENTIFIER SEMICOLON RBRACE INT_TYPE IDENTIFIER LPAREN RPAREN LBRACE RETURN THIS DOT IDENTIFIER SEMICOLON RBRACE RBRACE SEMICOLON" },
        {"constructors", true, "CLASS IDENTIFIER LBRACE INT_TYPE IDENTIFIER SEMICOLON IDENTIFIER LPAREN INT_TYPE IDENTIFIER RPAREN LBRACE THIS DOT IDENTIFIER ASSIGN IDENTIFIER SEMICOLON RBRACE RBRACE SEMICOLON IDENTIFIER IDENTIFIER LPAREN INT_LITERAL RPAREN SEMICOLON IDENTIFIER IDENTIFIER SEMICOLON IDENTIFIER IDENTIFIER LPAREN RPAREN SEMICOLON" },
        {"member operations", true, "IDENTIFIER DOT IDENTIFIER ASSIGN INT_LITERAL SEMICOLON IDENTIFIER DOT IDENTIFIER INC SEMICOLON INC THIS DOT IDENTIFIER SEMICOLON INT_TYPE IDENTIFIER ASSIGN IDENTIFIER DOT IDENTIFIER LPAREN RPAREN SEMICOLON THIS DOT IDENTIFIER LPAREN IDENTIFIER RPAREN SEMICOLON" },
        {"nested class in block", true, "LBRACE CLASS IDENTIFIER LBRACE RBRACE SEMICOLON IDENTIFIER IDENTIFIER SEMICOLON RBRACE" },
        {"semantic errors deferred", true, "IDENTIFIER IDENTIFIER SEMICOLON INT_TYPE IDENTIFIER SEMICOLON INT_TYPE IDENTIFIER ASSIGN IDENTIFIER SEMICOLON BREAK SEMICOLON CONTINUE SEMICOLON RETURN SEMICOLON THIS DOT IDENTIFIER ASSIGN INT_LITERAL SEMICOLON INT_TYPE IDENTIFIER ASSIGN STRING_LITERAL SEMICOLON" },
        {"duplicate case deferred", true, "SWITCH LPAREN IDENTIFIER RPAREN LBRACE CASE INT_LITERAL COLON CASE INT_LITERAL COLON RBRACE" },
        {"recursive function", true, "INT_TYPE IDENTIFIER LPAREN INT_TYPE IDENTIFIER RPAREN LBRACE IF LPAREN IDENTIFIER EQ INT_LITERAL RPAREN LBRACE RETURN INT_LITERAL SEMICOLON RBRACE RETURN IDENTIFIER LPAREN IDENTIFIER MINUS INT_LITERAL RPAREN SEMICOLON RBRACE" },
        {"constructor mismatch deferred", true, "CLASS IDENTIFIER LBRACE IDENTIFIER LPAREN RPAREN LBRACE RBRACE IDENTIFIER LPAREN RPAREN LBRACE RBRACE RBRACE SEMICOLON" },
        {"all type params", true, "STRING_TYPE IDENTIFIER LPAREN INT_TYPE IDENTIFIER COMMA FLOAT_TYPE IDENTIFIER COMMA BOOL_TYPE IDENTIFIER COMMA STRING_TYPE IDENTIFIER RPAREN LBRACE RETURN IDENTIFIER SEMICOLON RBRACE" },
        {"parentheses", true, "INT_TYPE IDENTIFIER ASSIGN LPAREN INT_LITERAL PLUS INT_LITERAL RPAREN MUL INT_LITERAL SEMICOLON" },
        {"missing semicolon", false, "INT_TYPE IDENTIFIER" },
        {"missing id", false, "INT_TYPE SEMICOLON" },
        {"missing initializer", false, "INT_TYPE IDENTIFIER ASSIGN SEMICOLON" },
        {"constant no initializer", false, "CONST INT_TYPE IDENTIFIER SEMICOLON" },
        {"multiple constants", false, "CONST INT_TYPE IDENTIFIER ASSIGN INT_LITERAL COMMA IDENTIFIER ASSIGN INT_LITERAL SEMICOLON" },
        {"void var", false, "VOID_TYPE IDENTIFIER SEMICOLON" },
        {"void parameter", false, "VOID_TYPE IDENTIFIER LPAREN VOID_TYPE IDENTIFIER RPAREN LBRACE RBRACE" },
        {"object param", false, "INT_TYPE IDENTIFIER LPAREN IDENTIFIER IDENTIFIER RPAREN LBRACE RBRACE" },
        {"object return", false, "IDENTIFIER IDENTIFIER LPAREN RPAREN LBRACE RBRACE" },
        {"prototype", false, "INT_TYPE IDENTIFIER LPAREN RPAREN SEMICOLON" },
        {"nested function", false, "LBRACE INT_TYPE IDENTIFIER LPAREN RPAREN LBRACE RBRACE RBRACE" },
        {"single statement if", true, "IF LPAREN IDENTIFIER RPAREN IDENTIFIER ASSIGN INT_LITERAL SEMICOLON" },
        {"single statement else", true, "IF LPAREN IDENTIFIER RPAREN IDENTIFIER INC SEMICOLON ELSE IDENTIFIER DEC SEMICOLON" },
        {"nested unbraced if", true, "IF LPAREN IDENTIFIER RPAREN IF LPAREN IDENTIFIER RPAREN BREAK SEMICOLON ELSE CONTINUE SEMICOLON" },
        {"unbraced declaration rejected", false, "IF LPAREN IDENTIFIER RPAREN INT_TYPE IDENTIFIER SEMICOLON" },
        {"else alone", false, "ELSE LBRACE RBRACE" },
        {"while no paren", false, "WHILE LPAREN IDENTIFIER LBRACE RBRACE" },
        {"do missing semicolon", false, "DO LBRACE RBRACE WHILE LPAREN IDENTIFIER RPAREN" },
        {"repeat missing semicolon", false, "REPEAT LBRACE RBRACE UNTIL LPAREN IDENTIFIER RPAREN" },
        {"for missing semicolon", false, "FOR LPAREN IDENTIFIER ASSIGN INT_LITERAL SEMICOLON IDENTIFIER LT INT_LITERAL RPAREN LBRACE RBRACE" },
        {"for const", false, "FOR LPAREN CONST INT_TYPE IDENTIFIER ASSIGN INT_LITERAL SEMICOLON SEMICOLON RPAREN LBRACE RBRACE" },
        {"for call update", false, "FOR LPAREN SEMICOLON SEMICOLON IDENTIFIER LPAREN RPAREN RPAREN LBRACE RBRACE" },
        {"case float", false, "SWITCH LPAREN IDENTIFIER RPAREN LBRACE CASE FLOAT_LITERAL COLON RBRACE" },
        {"case expression", false, "SWITCH LPAREN IDENTIFIER RPAREN LBRACE CASE INT_LITERAL PLUS INT_LITERAL COLON RBRACE" },
        {"default twice", false, "SWITCH LPAREN IDENTIFIER RPAREN LBRACE DEFAULT COLON DEFAULT COLON RBRACE" },
        {"default not last", false, "SWITCH LPAREN IDENTIFIER RPAREN LBRACE DEFAULT COLON CASE INT_LITERAL COLON RBRACE" },
        {"case outside", false, "CASE INT_LITERAL COLON" },
        {"class missing terminator", false, "CLASS IDENTIFIER LBRACE RBRACE" },
        {"class multiple attrs", false, "CLASS IDENTIFIER LBRACE INT_TYPE IDENTIFIER COMMA IDENTIFIER SEMICOLON RBRACE SEMICOLON" },
        {"attribute expr", false, "CLASS IDENTIFIER LBRACE INT_TYPE IDENTIFIER ASSIGN INT_LITERAL PLUS INT_LITERAL SEMICOLON RBRACE SEMICOLON" },
        {"attribute object", false, "CLASS IDENTIFIER LBRACE IDENTIFIER IDENTIFIER SEMICOLON RBRACE SEMICOLON" },
        {"nested class direct", false, "CLASS IDENTIFIER LBRACE CLASS IDENTIFIER LBRACE RBRACE SEMICOLON RBRACE SEMICOLON" },
        {"ctor outside", false, "IDENTIFIER LPAREN RPAREN LBRACE RBRACE" },
        {"object assignment initializer", false, "IDENTIFIER IDENTIFIER ASSIGN IDENTIFIER SEMICOLON" },
        {"member chain", false, "IDENTIFIER DOT IDENTIFIER DOT IDENTIFIER ASSIGN INT_LITERAL SEMICOLON" },
        {"bare this", false, "THIS ASSIGN INT_LITERAL SEMICOLON" },
        {"array", false, "INT_TYPE IDENTIFIER INVALID INT_LITERAL INVALID SEMICOLON" },
        {"chained assignment", false, "IDENTIFIER ASSIGN IDENTIFIER ASSIGN IDENTIFIER SEMICOLON" },
        {"update expression", true, "INT_TYPE IDENTIFIER ASSIGN IDENTIFIER INC SEMICOLON" },
        {"prefix and postfix expression", true, "INT_TYPE IDENTIFIER ASSIGN INC IDENTIFIER PLUS IDENTIFIER DEC SEMICOLON" },
        {"member decrement expression", true, "INT_TYPE IDENTIFIER ASSIGN DEC THIS DOT IDENTIFIER SEMICOLON" },
        {"update literal rejected", false, "INT_TYPE IDENTIFIER ASSIGN INC INT_LITERAL SEMICOLON" },
        {"expression statement", false, "IDENTIFIER PLUS IDENTIFIER SEMICOLON" },
        {"missing argument", false, "IDENTIFIER LPAREN INT_LITERAL COMMA RPAREN SEMICOLON" },
        {"missing parameter", false, "INT_TYPE IDENTIFIER LPAREN INT_TYPE RPAREN LBRACE RBRACE" },
        {"unbalanced expression", false, "INT_TYPE IDENTIFIER ASSIGN LPAREN INT_LITERAL PLUS INT_LITERAL SEMICOLON" },
        {"invalid token", false, "INT_TYPE INVALID SEMICOLON" },
        {"new unsupported", false, "IDENTIFIER IDENTIFIER ASSIGN IDENTIFIER IDENTIFIER LPAREN RPAREN SEMICOLON" },
    };
    int passed = 0;
    for (const auto& test : tests)
    {
        tokens.clear();
        cursor = 0;
        std::istringstream input(test.sequence);
        for (std::string token; input >> token;) tokens.push_back(token);
        compiler::ParseContext context;
        compiler::Parser parser(context);
        // Suppress expected syntax diagnostics for negative cases only.
        std::ostringstream diagnostics;
        auto* saved = std::cerr.rdbuf(diagnostics.rdbuf());
        const int result = parser.parse();
        std::cerr.rdbuf(saved);
        const bool ok = test.valid ? result == 0 : result == 1;
        std::cout << (ok ? "PASS " : "FAIL ") << test.name << '\n';
        if (!ok) std::cerr << diagnostics.str();
        if (ok) ++passed;
    }
    const int total = static_cast<int>(sizeof(tests) / sizeof(tests[0]));
    std::cout << passed << '/' << total << " parser tests passed.\n";
    return passed == total ? 0 : 1;
}
