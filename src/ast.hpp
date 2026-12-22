/*
 * CoreLang abstract syntax tree.
 *
 * Built by the Bison actions in parser.y. Nodes own their children through
 * shared_ptr, keep child lists in source order and carry compiler-owned spans.
 * Semantic analysis annotates the nodes in place (resolved symbol ids, types,
 * widening sites); the flow and IR passes read those annotations instead of
 * repeating name lookup. Parse errors that were recovered from are kept as
 * Error nodes so later passes can skip them.
 */
#ifndef CORELANG_AST_HPP
#define CORELANG_AST_HPP

#include <memory>
#include <string>
#include <vector>

#include "diagnostics.hpp"

namespace compiler {

enum class BaseType { Int, Float, Bool, String, Char, Void, Object, Error };

// A resolved type. Object types name their class by symbol id.
struct Type {
    BaseType base = BaseType::Error;
    int classId = -1;

    bool operator==(const Type& other) const
    {
        return base == other.base && (base != BaseType::Object || classId == other.classId);
    }
    bool operator!=(const Type& other) const { return !(*this == other); }

    bool isError() const { return base == BaseType::Error; }
    bool isNumeric() const { return base == BaseType::Int || base == BaseType::Float; }
};

inline Type makeType(BaseType base) { return Type{base, -1}; }
inline Type objectType(int classId) { return Type{BaseType::Object, classId}; }

enum class UnaryOp { Plus, Minus, Not };
enum class BinaryOp { Add, Sub, Mul, Div, Mod, Lt, Gt, Le, Ge, Eq, Ne, And, Or };
enum class AssignOp { Assign, Add, Sub, Mul, Div, Mod };

// name, object.member or this.member as written in the source.
enum class RefKind { Name, Member, ThisMember };

struct Reference {
    RefKind kind = RefKind::Name;
    std::string name;    // Name: the identifier. Member: the object name.
    std::string member;  // Member / ThisMember: the member name.
    Span span;
    Span nameSpan;
    Span memberSpan;

    // Semantic annotations.
    int symbol = -1;        // variable / function / object symbol, or the callee
    int memberSymbol = -1;  // resolved field or method for Member / ThisMember
    bool implicitMember = false;  // a bare name that resolved to a member of `this`
    Type type;
};

enum class ExprKind { IntLit, FloatLit, BoolLit, StringLit, CharLit, Ref, Call, Update, Unary, Binary, Error };

struct Expr;
using ExprPtr = std::shared_ptr<Expr>;

struct Expr {
    int id = 0;
    ExprKind kind = ExprKind::Error;
    Span span;
    std::string text;  // literal lexeme (strings keep their quotes)
    UnaryOp unaryOp = UnaryOp::Plus;
    BinaryOp binaryOp = BinaryOp::Add;
    Reference ref;               // Ref, Call and Update
    bool increment = true;       // Update: increment or decrement
    bool prefix = false;         // Update: new or old value
    std::vector<ExprPtr> args;   // Call
    ExprPtr lhs;                 // Unary operand, Binary left
    ExprPtr rhs;                 // Binary right

    // Semantic annotations.
    Type type;
    bool widen = false;  // an int value that must be converted to float here
};

enum class StmtKind {
    VarDecl, ConstDecl, ObjectDecl, Assign, Update, CallStmt, If, While, DoWhile,
    RepeatUntil, For, Switch, Break, Continue, Return, Block, Empty, ClassDef,
    FuncDef, Error
};

struct Stmt;
using StmtPtr = std::shared_ptr<Stmt>;

struct Declarator {
    std::string name;
    Span span;
    ExprPtr init;
    int symbol = -1;
};

struct Param {
    BaseType type = BaseType::Int;
    std::string name;
    Span span;
    ExprPtr defaultValue;  // null for a required parameter
    int symbol = -1;
};

struct SwitchCase {
    bool isDefault = false;
    std::string text;  // signed lexeme as written, e.g. "-3"
    Span span;
    std::vector<StmtPtr> body;
    long long value = 0;  // set by semantic analysis
};

struct FieldDecl {
    BaseType type = BaseType::Int;
    std::string name;
    Span span;
    bool hasInit = false;
    std::string initText;  // signed literal lexeme
    BaseType initType = BaseType::Int;
    int symbol = -1;
};

struct ClassMember {
    bool isField = false;
    FieldDecl field;
    StmtPtr method;  // FuncDef (also constructors) when !isField
};

struct Stmt {
    int id = 0;
    StmtKind kind = StmtKind::Error;
    Span span;

    // VarDecl / ConstDecl
    BaseType declType = BaseType::Int;
    std::vector<Declarator> declarators;

    // ObjectDecl
    std::string className;
    Span classSpan;
    std::string objectName;
    Span nameSpan;
    std::vector<ExprPtr> args;
    bool hasCtorArgs = false;   // written with parentheses
    int classSymbol = -1;
    int ctorSymbol = -1;        // explicit constructor that runs, or -1
    int objectSymbol = -1;

    // Assign (an Update statement instead holds an Update expression).
    Reference ref;
    AssignOp assignOp = AssignOp::Assign;

    // Condition, selector, returned value, assigned value or call expression.
    ExprPtr expr;

    // If / loops / For
    StmtPtr thenStmt;   // If: statement. Loops: the body block.
    StmtPtr elseStmt;   // If: statement, or null
    StmtPtr init;       // For: VarDecl or Assign, or null
    StmtPtr update;     // For: Assign or Update, or null

    // Block, function body, switch cases, class members
    std::vector<StmtPtr> body;
    std::vector<SwitchCase> cases;
    std::vector<ClassMember> members;

    // FuncDef (functions, methods and constructors)
    std::string funcName;
    Span nameSpanFunc;
    BaseType returnType = BaseType::Void;
    bool isConstructor = false;
    std::vector<Param> params;

    // Semantic annotations
    int symbol = -1;  // function / class symbol
    int scope = -1;   // scope opened by this node (block, function, for, switch, class)
};

struct Program {
    std::vector<StmtPtr> items;
};

inline const char* baseTypeName(BaseType base)
{
    switch (base) {
    case BaseType::Int: return "int";
    case BaseType::Float: return "float";
    case BaseType::Bool: return "bool";
    case BaseType::String: return "string";
    case BaseType::Char: return "char";
    case BaseType::Void: return "void";
    case BaseType::Object: return "object";
    case BaseType::Error: return "<error>";
    }
    return "<error>";
}

} // namespace compiler

#endif
