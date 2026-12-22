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
    #include "ast.hpp"
    #include "diagnostics.hpp"

    #include <string>
    #include <vector>

    namespace compiler {
        // A signed literal used as a class attribute initializer.
        struct LiteralValue {
            bool present = false;
            std::string text;
            BaseType type = BaseType::Int;
        };

        // State owned by one compilation: diagnostics, the AST under
        // construction and the node-id counter.
        struct ParseContext {
            DiagnosticCollector diagnostics;
            Program program;
            int nextNodeId = 1;

            StmtPtr newStmt(StmtKind kind, Span span)
            {
                auto node = std::make_shared<Stmt>();
                node->id = nextNodeId++;
                node->kind = kind;
                node->span = span;
                return node;
            }

            ExprPtr newExpr(ExprKind kind, Span span)
            {
                auto node = std::make_shared<Expr>();
                node->id = nextNodeId++;
                node->kind = kind;
                node->span = span;
                return node;
            }
        };
    }
}

%parse-param { compiler::ParseContext& parseContext }

%code {
    #include <iostream>

    compiler::Parser::symbol_type yylex();

    namespace {
        compiler::Span spanOf(const compiler::location& l)
        {
            return {{l.begin.line, l.begin.column}, {l.end.line, l.end.column}};
        }

        compiler::ExprPtr makeBinary(compiler::ParseContext& ctx,
                                     compiler::BinaryOp op,
                                     compiler::ExprPtr lhs,
                                     compiler::ExprPtr rhs,
                                     const compiler::location& loc)
        {
            auto node = ctx.newExpr(compiler::ExprKind::Binary, spanOf(loc));
            node->binaryOp = op;
            node->lhs = std::move(lhs);
            node->rhs = std::move(rhs);
            return node;
        }

        compiler::ExprPtr makeUnary(compiler::ParseContext& ctx,
                                    compiler::UnaryOp op,
                                    compiler::ExprPtr operand,
                                    const compiler::location& loc)
        {
            auto node = ctx.newExpr(compiler::ExprKind::Unary, spanOf(loc));
            node->unaryOp = op;
            node->lhs = std::move(operand);
            return node;
        }

        compiler::ExprPtr makeLiteral(compiler::ParseContext& ctx,
                                      compiler::ExprKind kind,
                                      const std::string& text,
                                      const compiler::location& loc)
        {
            auto node = ctx.newExpr(kind, spanOf(loc));
            node->text = text;
            return node;
        }

        compiler::ExprPtr makeUpdate(compiler::ParseContext& ctx,
                                     compiler::Reference ref,
                                     bool increment, bool prefix,
                                     const compiler::location& loc)
        {
            auto node = ctx.newExpr(compiler::ExprKind::Update, spanOf(loc));
            node->ref = std::move(ref);
            node->increment = increment;
            node->prefix = prefix;
            return node;
        }

        compiler::BaseType literalType(const compiler::Expr& e)
        {
            switch (e.kind) {
            case compiler::ExprKind::IntLit: return compiler::BaseType::Int;
            case compiler::ExprKind::FloatLit: return compiler::BaseType::Float;
            case compiler::ExprKind::BoolLit: return compiler::BaseType::Bool;
            case compiler::ExprKind::CharLit: return compiler::BaseType::Char;
            default: return compiler::BaseType::String;
            }
        }
    }
}

/* Scanner-control tokens (2) */
%token END 0 "end of file"
%token INVALID "invalid character"

/* Reserved keywords */
%token INT_TYPE     "int"
%token FLOAT_TYPE   "float"
%token BOOL_TYPE    "bool"
%token STRING_TYPE  "string"
%token CHAR_TYPE    "char"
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

/* Identifiers and literals: original lexemes. */
%token <std::string> IDENTIFIER      "identifier"
%token <std::string> INT_LITERAL     "integer literal"
%token <std::string> FLOAT_LITERAL   "floating-point literal"
%token <std::string> STRING_LITERAL  "string literal"
%token <std::string> CHAR_LITERAL    "character literal"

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

/* Bind else to the nearest unmatched if. Existing tokens provide the
 * precedence levels, so the scanner's token contract stays the same. */
%precedence IF
%precedence ELSE
%type <compiler::BaseType> primitive_type
%type <compiler::StmtPtr> global_item block_item declaration primitive_declaration
%type <compiler::StmtPtr> declarators constant_declaration object_declaration
%type <compiler::StmtPtr> function_definition callable_tail constructor_definition
%type <compiler::StmtPtr> class_definition statement block if_statement else_opt
%type <compiler::StmtPtr> while_statement do_while_statement repeat_statement
%type <compiler::StmtPtr> for_statement switch_statement break_statement
%type <compiler::StmtPtr> continue_statement return_statement assignment update
%type <compiler::StmtPtr> for_init_opt for_update_opt
%type <compiler::Declarator> declarator
%type <std::vector<compiler::StmtPtr>> block_items
%type <std::vector<compiler::Param>> parameters_opt parameters
%type <compiler::Param> parameter
%type <std::vector<compiler::ExprPtr>> arguments_opt arguments
%type <std::vector<compiler::ClassMember>> class_members
%type <compiler::ClassMember> class_member
%type <compiler::FieldDecl> attribute_declaration
%type <compiler::LiteralValue> attribute_initializer_opt signed_literal
%type <compiler::Reference> reference
%type <compiler::AssignOp> assignment_operator
%type <std::vector<compiler::SwitchCase>> case_sections default_opt
%type <compiler::SwitchCase> case_section
%type <std::string> signed_integer
%type <compiler::ExprPtr> expression expression_opt logical_or logical_and equality
%type <compiler::ExprPtr> relational additive multiplicative unary postfix primary literal call
%type <compiler::ExprPtr> prefix_update postfix_update update_expression
%type <compiler::ExprPtr> parameter_default_opt

%start program

%%

/* ============================================================
 * 1. Program structure
 * ============================================================ */

program:
      global_items
      {
          if (parseContext.diagnostics.hasErrors()) {
              YYABORT;
          }
      }
;

global_items:
      %empty                  { }
    | global_items global_item
      {
          // Keep completed items even if a later item fails at EOF.
          parseContext.program.items.push_back(std::move($2));
      }
;

global_item:
      block_item              { $$ = $1; }
    | function_definition     { $$ = $1; }
;

block_items:
      %empty                  { }
    | block_items block_item
      {
          $$ = std::move($1);
          $$.push_back($2);
      }
;

block_item:
      declaration SEMICOLON   { $$ = $1; }
    | class_definition        { $$ = $1; }
    | statement               { $$ = $1; }
    | error SEMICOLON
      {
          // Resynchronize after a malformed statement.
          yyerrok;
          $$ = parseContext.newStmt(compiler::StmtKind::Error, spanOf(@$));
      }
;


/* ============================================================
 * 2. Declarations and types
 * ============================================================ */

primitive_type:
      INT_TYPE    { $$ = compiler::BaseType::Int; }
    | FLOAT_TYPE  { $$ = compiler::BaseType::Float; }
    | BOOL_TYPE   { $$ = compiler::BaseType::Bool; }
    | STRING_TYPE { $$ = compiler::BaseType::String; }
    | CHAR_TYPE   { $$ = compiler::BaseType::Char; }
;

declaration:
      primitive_declaration   { $$ = $1; }
    | constant_declaration    { $$ = $1; }
    | object_declaration      { $$ = $1; }
;

primitive_declaration:
      declarators             { $$ = $1; }
;

declarators:
      primitive_type declarator
      {
          $$ = parseContext.newStmt(compiler::StmtKind::VarDecl, spanOf(@$));
          $$->declType = $1;
          $$->declarators.push_back($2);
      }
    | declarators COMMA declarator
      {
          $$ = $1;
          $$->span = spanOf(@$);
          $$->declarators.push_back($3);
      }
;

declarator:
      IDENTIFIER
      {
          $$.name = $1;
          $$.span = spanOf(@1);
      }
    | IDENTIFIER ASSIGN expression
      {
          $$.name = $1;
          $$.span = spanOf(@1);
          $$.init = $3;
      }
;

constant_declaration:
      CONST primitive_type IDENTIFIER ASSIGN expression
      {
          $$ = parseContext.newStmt(compiler::StmtKind::ConstDecl, spanOf(@$));
          $$->declType = $2;
          compiler::Declarator d;
          d.name = $3;
          d.span = spanOf(@3);
          d.init = $5;
          $$->declarators.push_back(d);
      }
;

object_declaration:
      IDENTIFIER IDENTIFIER
      {
          $$ = parseContext.newStmt(compiler::StmtKind::ObjectDecl, spanOf(@$));
          $$->className = $1;
          $$->classSpan = spanOf(@1);
          $$->objectName = $2;
          $$->nameSpan = spanOf(@2);
      }
    | IDENTIFIER IDENTIFIER LPAREN arguments_opt RPAREN
      {
          $$ = parseContext.newStmt(compiler::StmtKind::ObjectDecl, spanOf(@$));
          $$->className = $1;
          $$->classSpan = spanOf(@1);
          $$->objectName = $2;
          $$->nameSpan = spanOf(@2);
          $$->args = std::move($4);
          $$->hasCtorArgs = true;
      }
;


/* ============================================================
 * 3. Functions and arguments
 * ============================================================ */

function_definition:
      primitive_type IDENTIFIER callable_tail
      {
          $$ = $3;
          $$->span = spanOf(@$);
          $$->returnType = $1;
          $$->funcName = $2;
          $$->nameSpanFunc = spanOf(@2);
      }
    | VOID_TYPE IDENTIFIER callable_tail
      {
          $$ = $3;
          $$->span = spanOf(@$);
          $$->returnType = compiler::BaseType::Void;
          $$->funcName = $2;
          $$->nameSpanFunc = spanOf(@2);
      }
;

// Parameters and outermost body declarations share the callable's scope; the
// semantic pass opens that scope. Blocks nested in the body open their own.
callable_tail:
      LPAREN parameters_opt RPAREN LBRACE block_items RBRACE
      {
          $$ = parseContext.newStmt(compiler::StmtKind::FuncDef, spanOf(@$));
          $$->params = std::move($2);
          $$->body = std::move($5);
      }
    | LPAREN error RPAREN LBRACE block_items RBRACE
      {
          yyerrok;
          // A damaged parameter list cannot supply a reliable signature.
          $$ = parseContext.newStmt(compiler::StmtKind::Error, spanOf(@$));
      }
;

parameters_opt:
      %empty                  { }
    | parameters              { $$ = std::move($1); }
;

parameters:
      parameter               { $$.push_back($1); }
    | parameters COMMA parameter
      {
          $$ = std::move($1);
          $$.push_back($3);
      }
;

parameter:
      primitive_type IDENTIFIER parameter_default_opt
      {
          $$.type = $1;
          $$.name = $2;
          $$.span = spanOf(@2);
          $$.defaultValue = $3;
      }
;

parameter_default_opt:
      %empty                  { }
    | ASSIGN expression       { $$ = $2; }
;

arguments_opt:
      %empty                  { }
    | arguments               { $$ = std::move($1); }
;

arguments:
      expression              { $$.push_back($1); }
    | arguments COMMA expression
      {
          $$ = std::move($1);
          $$.push_back($3);
      }
;


/* ============================================================
 * 4. Classes and constructors
 * ============================================================ */

class_definition:
      CLASS IDENTIFIER LBRACE class_members RBRACE SEMICOLON
      {
          $$ = parseContext.newStmt(compiler::StmtKind::ClassDef, spanOf(@$));
          $$->className = $2;
          $$->nameSpan = spanOf(@2);
          $$->members = std::move($4);
      }
;

class_members:
      %empty                  { }
    | class_members class_member
      {
          $$ = std::move($1);
          $$.push_back($2);
      }
;

class_member:
      attribute_declaration SEMICOLON
      {
          $$.isField = true;
          $$.field = $1;
      }
    | function_definition
      {
          $$.isField = false;
          $$.method = $1;
      }
    | constructor_definition
      {
          $$.isField = false;
          $$.method = $1;
      }
    | error SEMICOLON
      {
          yyerrok;
          $$.isField = false;
          $$.method = parseContext.newStmt(compiler::StmtKind::Error, spanOf(@$));
      }
;

attribute_declaration:
      primitive_type IDENTIFIER attribute_initializer_opt
      {
          $$.type = $1;
          $$.name = $2;
          $$.span = spanOf(@2);
          $$.hasInit = $3.present;
          $$.initText = $3.text;
          $$.initType = $3.type;
      }
;

attribute_initializer_opt:
      %empty                  { }
    | ASSIGN signed_literal   { $$ = $2; }
;

signed_literal:
      literal
      {
          $$.present = true;
          $$.text = $1->text;
          $$.type = literalType(*$1);
      }
    | PLUS INT_LITERAL
      {
          $$.present = true;
          $$.text = "+" + $2;
          $$.type = compiler::BaseType::Int;
      }
    | MINUS INT_LITERAL
      {
          $$.present = true;
          $$.text = "-" + $2;
          $$.type = compiler::BaseType::Int;
      }
    | PLUS FLOAT_LITERAL
      {
          $$.present = true;
          $$.text = "+" + $2;
          $$.type = compiler::BaseType::Float;
      }
    | MINUS FLOAT_LITERAL
      {
          $$.present = true;
          $$.text = "-" + $2;
          $$.type = compiler::BaseType::Float;
      }
;

constructor_definition:
      IDENTIFIER callable_tail
      {
          $$ = $2;
          $$->span = spanOf(@$);
          $$->isConstructor = true;
          $$->funcName = $1;
          $$->nameSpanFunc = spanOf(@1);
          $$->returnType = compiler::BaseType::Void;
      }
;


/* ============================================================
 * 5. References, calls, assignments and updates
 * ============================================================ */

reference:
      IDENTIFIER
      {
          $$.kind = compiler::RefKind::Name;
          $$.name = $1;
          $$.span = spanOf(@$);
          $$.nameSpan = spanOf(@1);
      }
    | IDENTIFIER DOT IDENTIFIER
      {
          $$.kind = compiler::RefKind::Member;
          $$.name = $1;
          $$.member = $3;
          $$.span = spanOf(@$);
          $$.nameSpan = spanOf(@1);
          $$.memberSpan = spanOf(@3);
      }
    | THIS DOT IDENTIFIER
      {
          $$.kind = compiler::RefKind::ThisMember;
          $$.name = "this";
          $$.member = $3;
          $$.span = spanOf(@$);
          $$.nameSpan = spanOf(@1);
          $$.memberSpan = spanOf(@3);
      }
;

call:
      reference LPAREN arguments_opt RPAREN
      {
          $$ = parseContext.newExpr(compiler::ExprKind::Call, spanOf(@$));
          $$->ref = $1;
          $$->args = std::move($3);
      }
;

assignment:
      reference assignment_operator expression
      {
          $$ = parseContext.newStmt(compiler::StmtKind::Assign, spanOf(@$));
          $$->ref = $1;
          $$->assignOp = $2;
          $$->expr = $3;
      }
;

assignment_operator:
      ASSIGN         { $$ = compiler::AssignOp::Assign; }
    | PLUS_ASSIGN    { $$ = compiler::AssignOp::Add; }
    | MINUS_ASSIGN   { $$ = compiler::AssignOp::Sub; }
    | MUL_ASSIGN     { $$ = compiler::AssignOp::Mul; }
    | DIV_ASSIGN     { $$ = compiler::AssignOp::Div; }
    | MOD_ASSIGN     { $$ = compiler::AssignOp::Mod; }
;

update:
      update_expression
      {
          $$ = parseContext.newStmt(compiler::StmtKind::Update, spanOf(@$));
          $$->expr = $1;
      }
;

update_expression:
      prefix_update             { $$ = $1; }
    | postfix_update            { $$ = $1; }
;

prefix_update:
      INC reference
      { $$ = makeUpdate(parseContext, $2, true, true, @$); }
    | DEC reference
      { $$ = makeUpdate(parseContext, $2, false, true, @$); }
;

postfix_update:
      reference INC
      { $$ = makeUpdate(parseContext, $1, true, false, @$); }
    | reference DEC
      { $$ = makeUpdate(parseContext, $1, false, false, @$); }
;


/* ============================================================
 * 6. Statements and blocks
 * ============================================================ */

statement:
      assignment SEMICOLON         { $$ = $1; $$->span = spanOf(@$); }
    | update SEMICOLON             { $$ = $1; $$->span = spanOf(@$); }
    | call SEMICOLON
      {
          $$ = parseContext.newStmt(compiler::StmtKind::CallStmt, spanOf(@$));
          $$->expr = $1;
      }
    | if_statement                 { $$ = $1; }
    | while_statement              { $$ = $1; }
    | do_while_statement           { $$ = $1; }
    | repeat_statement             { $$ = $1; }
    | for_statement                { $$ = $1; }
    | switch_statement             { $$ = $1; }
    | break_statement              { $$ = $1; }
    | continue_statement           { $$ = $1; }
    | return_statement             { $$ = $1; }
    | block                        { $$ = $1; }
    | SEMICOLON
      {
          $$ = parseContext.newStmt(compiler::StmtKind::Empty, spanOf(@$));
      }
;

block:
      LBRACE block_items RBRACE
      {
          $$ = parseContext.newStmt(compiler::StmtKind::Block, spanOf(@$));
          $$->body = std::move($2);
      }
;


/* ============================================================
 * 7. Conditional statements
 * ============================================================ */

if_statement:
      IF LPAREN expression RPAREN statement else_opt
      {
          $$ = parseContext.newStmt(compiler::StmtKind::If, spanOf(@$));
          $$->expr = $3;
          $$->thenStmt = $5;
          $$->elseStmt = $6;
      }
    | IF LPAREN error RPAREN statement else_opt
      {
          yyerrok;
          $$ = parseContext.newStmt(compiler::StmtKind::Error, spanOf(@$));
      }
;

else_opt:
      %empty %prec IF       { }
    | ELSE statement        { $$ = $2; }
;


/* ============================================================
 * 8. Loops
 * ============================================================ */

while_statement:
      WHILE LPAREN expression RPAREN block
      {
          $$ = parseContext.newStmt(compiler::StmtKind::While, spanOf(@$));
          $$->expr = $3;
          $$->thenStmt = $5;
      }
    | WHILE LPAREN error RPAREN block
      {
          yyerrok;
          $$ = parseContext.newStmt(compiler::StmtKind::Error, spanOf(@$));
      }
;

do_while_statement:
      DO block WHILE LPAREN expression RPAREN SEMICOLON
      {
          $$ = parseContext.newStmt(compiler::StmtKind::DoWhile, spanOf(@$));
          $$->thenStmt = $2;
          $$->expr = $5;
      }
    | DO block WHILE LPAREN error RPAREN SEMICOLON
      {
          yyerrok;
          $$ = parseContext.newStmt(compiler::StmtKind::Error, spanOf(@$));
      }
;

repeat_statement:
      REPEAT block UNTIL LPAREN expression RPAREN SEMICOLON
      {
          $$ = parseContext.newStmt(compiler::StmtKind::RepeatUntil, spanOf(@$));
          $$->thenStmt = $2;
          $$->expr = $5;
      }
    | REPEAT block UNTIL LPAREN error RPAREN SEMICOLON
      {
          yyerrok;
          $$ = parseContext.newStmt(compiler::StmtKind::Error, spanOf(@$));
      }
;

for_statement:
      FOR LPAREN for_init_opt SEMICOLON expression_opt
      SEMICOLON for_update_opt RPAREN block
      {
          $$ = parseContext.newStmt(compiler::StmtKind::For, spanOf(@$));
          $$->init = $3;
          $$->expr = $5;
          $$->update = $7;
          $$->thenStmt = $9;
      }
    | FOR LPAREN error RPAREN block
      {
          yyerrok;
          $$ = parseContext.newStmt(compiler::StmtKind::Error, spanOf(@$));
      }
;

for_init_opt:
      %empty                  { }
    | primitive_declaration   { $$ = $1; }
    | assignment              { $$ = $1; }
;

expression_opt:
      %empty                  { }
    | expression              { $$ = $1; }
;

for_update_opt:
      %empty                  { }
    | assignment              { $$ = $1; }
    | update                  { $$ = $1; }
;


/* ============================================================
 * 9. Switch statements
 * ============================================================ */

switch_statement:
      SWITCH LPAREN expression RPAREN LBRACE case_sections default_opt RBRACE
      {
          $$ = parseContext.newStmt(compiler::StmtKind::Switch, spanOf(@$));
          $$->expr = $3;
          $$->cases = std::move($6);
          for (auto& section : $7) {
              $$->cases.push_back(std::move(section));
          }
      }
    | SWITCH LPAREN error RPAREN LBRACE case_sections default_opt RBRACE
      {
          yyerrok;
          $$ = parseContext.newStmt(compiler::StmtKind::Error, spanOf(@$));
      }
;

case_sections:
      %empty                  { }
    | case_sections case_section
      {
          $$ = std::move($1);
          $$.push_back($2);
      }
;

case_section:
      CASE signed_integer COLON block_items
      {
          $$.isDefault = false;
          $$.text = $2;
          $$.span = spanOf(@$);
          $$.body = std::move($4);
      }
;

signed_integer:
      INT_LITERAL             { $$ = $1; }
    | PLUS INT_LITERAL        { $$ = "+" + $2; }
    | MINUS INT_LITERAL       { $$ = "-" + $2; }
;

default_opt:
      %empty                  { }
    | DEFAULT COLON block_items
      {
          compiler::SwitchCase section;
          section.isDefault = true;
          section.span = spanOf(@$);
          section.body = std::move($3);
          $$.push_back(std::move(section));
      }
;


/* ============================================================
 * 10. Jump statements
 * ============================================================ */

break_statement:
      BREAK SEMICOLON
      {
          $$ = parseContext.newStmt(compiler::StmtKind::Break, spanOf(@$));
      }
;

continue_statement:
      CONTINUE SEMICOLON
      {
          $$ = parseContext.newStmt(compiler::StmtKind::Continue, spanOf(@$));
      }
;

return_statement:
      RETURN expression_opt SEMICOLON
      {
          $$ = parseContext.newStmt(compiler::StmtKind::Return, spanOf(@$));
          $$->expr = $2;
      }
;


/* ============================================================
 * 11. Expressions (lowest to highest precedence)
 * ============================================================ */

expression:
      logical_or                { $$ = $1; }
;

logical_or:
      logical_and               { $$ = $1; }
    | logical_or OR logical_and
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Or, $1, $3, @$); }
;

logical_and:
      equality                  { $$ = $1; }
    | logical_and AND equality
      { $$ = makeBinary(parseContext, compiler::BinaryOp::And, $1, $3, @$); }
;

equality:
      relational                { $$ = $1; }
    | equality EQ relational
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Eq, $1, $3, @$); }
    | equality NEQ relational
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Ne, $1, $3, @$); }
;

relational:
      additive                  { $$ = $1; }
    | relational LT additive
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Lt, $1, $3, @$); }
    | relational GT additive
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Gt, $1, $3, @$); }
    | relational LEQ additive
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Le, $1, $3, @$); }
    | relational GEQ additive
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Ge, $1, $3, @$); }
;

additive:
      multiplicative            { $$ = $1; }
    | additive PLUS multiplicative
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Add, $1, $3, @$); }
    | additive MINUS multiplicative
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Sub, $1, $3, @$); }
;

multiplicative:
      unary                     { $$ = $1; }
    | multiplicative MUL unary
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Mul, $1, $3, @$); }
    | multiplicative DIV unary
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Div, $1, $3, @$); }
    | multiplicative MOD unary
      { $$ = makeBinary(parseContext, compiler::BinaryOp::Mod, $1, $3, @$); }
;

unary:
      postfix                   { $$ = $1; }
    | prefix_update             { $$ = $1; }
    | PLUS unary
      { $$ = makeUnary(parseContext, compiler::UnaryOp::Plus, $2, @$); }
    | MINUS unary
      { $$ = makeUnary(parseContext, compiler::UnaryOp::Minus, $2, @$); }
    | NOT unary
      { $$ = makeUnary(parseContext, compiler::UnaryOp::Not, $2, @$); }
;

postfix:
      primary                   { $$ = $1; }
    | postfix_update            { $$ = $1; }
;

primary:
      literal                   { $$ = $1; }
    | reference
      {
          $$ = parseContext.newExpr(compiler::ExprKind::Ref, spanOf(@$));
          $$->ref = $1;
      }
    | call                      { $$ = $1; }
    | LPAREN expression RPAREN  { $$ = $2; }
;

literal:
      INT_LITERAL
      { $$ = makeLiteral(parseContext, compiler::ExprKind::IntLit, $1, @$); }
    | FLOAT_LITERAL
      { $$ = makeLiteral(parseContext, compiler::ExprKind::FloatLit, $1, @$); }
    | STRING_LITERAL
      { $$ = makeLiteral(parseContext, compiler::ExprKind::StringLit, $1, @$); }
    | CHAR_LITERAL
      { $$ = makeLiteral(parseContext, compiler::ExprKind::CharLit, $1, @$); }
    | TRUE
      { $$ = makeLiteral(parseContext, compiler::ExprKind::BoolLit, "true", @$); }
    | FALSE
      { $$ = makeLiteral(parseContext, compiler::ExprKind::BoolLit, "false", @$); }
;

%%

void compiler::Parser::error(const location_type& loc,
                             const std::string& message)
{
    parseContext.diagnostics.error(compiler::Phase::Syntax, "syntax-error",
                                   message, spanOf(loc));
}
