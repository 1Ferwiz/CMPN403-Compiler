/*
 * CoreLang semantic analysis: scopes, names, types, calls, classes, objects.
 *
 * Declarations are processed in source order. A function is registered before
 * its body so it can recurse; a class is registered before its body and all of
 * its member signatures are collected before any method body is analyzed.
 * Parameters and the outermost body declarations of a callable share one
 * scope, whose parent is the enclosing class scope for methods and
 * constructors, so unqualified names resolve locals first, then members, then
 * enclosing scopes.
 *
 * A problem that makes a node's type unknowable gives it Type::Error, and
 * checks that involve an error type stay silent to avoid cascades.
 */
#include "semantic.hpp"

#include <cmath>
#include <cstdlib>
#include <map>
#include <string>

namespace compiler {

namespace {

const char* binaryOpText(BinaryOp op)
{
    switch (op) {
    case BinaryOp::Add: return "+";
    case BinaryOp::Sub: return "-";
    case BinaryOp::Mul: return "*";
    case BinaryOp::Div: return "/";
    case BinaryOp::Mod: return "%";
    case BinaryOp::Lt: return "<";
    case BinaryOp::Gt: return ">";
    case BinaryOp::Le: return "<=";
    case BinaryOp::Ge: return ">=";
    case BinaryOp::Eq: return "==";
    case BinaryOp::Ne: return "!=";
    case BinaryOp::And: return "&&";
    case BinaryOp::Or: return "||";
    }
    return "?";
}

const char* assignOpText(AssignOp op)
{
    switch (op) {
    case AssignOp::Assign: return "=";
    case AssignOp::Add: return "+=";
    case AssignOp::Sub: return "-=";
    case AssignOp::Mul: return "*=";
    case AssignOp::Div: return "/=";
    case AssignOp::Mod: return "%=";
    }
    return "=";
}

// Largest magnitude an int literal can have is 2^31 (only valid after unary
// minus). Returns false when the digits exceed it.
bool parseMagnitude(const std::string& digits, unsigned long long& value)
{
    value = 0;
    for (char c : digits) {
        value = value * 10 + static_cast<unsigned long long>(c - '0');
        if (value > 2147483648ULL) {
            return false;
        }
    }
    return true;
}

bool isPrimitive(const Type& type)
{
    return type.base == BaseType::Int || type.base == BaseType::Float ||
           type.base == BaseType::Bool || type.base == BaseType::String ||
           type.base == BaseType::Char;
}

std::string defaultTextFor(BaseType type)
{
    switch (type) {
    case BaseType::Int: return "0";
    case BaseType::Float: return "0.0";
    case BaseType::Bool: return "false";
    case BaseType::Char: return "'\\0'";
    default: return "\"\"";
    }
}

class Analyzer {
public:
    Analyzer(Program& program, SymbolTable& table, DiagnosticCollector& diagnostics)
        : program_(program), table_(table), diag_(diagnostics)
    {
    }

    void run()
    {
        for (auto& item : program_.items) {
            analyzeStmt(item);
        }
    }

private:
    Program& program_;
    SymbolTable& table_;
    DiagnosticCollector& diag_;

    int currentClass_ = -1;
    int currentCallable_ = -1;
    int callableScope_ = -1;
    std::string callableName_;
    bool inCallable_ = false;
    bool inConstructor_ = false;
    Type returnType_ = makeType(BaseType::Void);
    int loopDepth_ = 0;
    int switchDepth_ = 0;

    // ---- reporting helpers -------------------------------------------------

    void error(const std::string& code, const std::string& message, const Span& span)
    {
        diag_.error(Phase::Semantic, code, message, span);
    }

    std::string typeName(const Type& type) const { return table_.typeName(type); }

    // ---- declarations ------------------------------------------------------

    int declareSymbol(Symbol symbol)
    {
        int existing = -1;
        const Span span = symbol.span;
        const std::string name = symbol.name;
        const int id = table_.declare(std::move(symbol), &existing);
        if (id < 0) {
            error("duplicate-declaration", "duplicate declaration of '" + name + "'", span);
        }
        return id;
    }

    // ---- name resolution ---------------------------------------------------

    // Block-local state of an enclosing scope cannot be reached from inside a
    // function or method body; only globals can.
    void checkCapture(int id, const Span& span)
    {
        if (callableScope_ < 0) {
            return;
        }
        const Symbol& symbol = table_.at(id);
        const bool valueLike = symbol.kind == SymbolKind::Variable ||
                               symbol.kind == SymbolKind::Constant ||
                               symbol.kind == SymbolKind::Parameter ||
                               symbol.kind == SymbolKind::Object;
        if (valueLike && symbol.scope != 0 && !table_.isInside(symbol.scope, callableScope_)) {
            error("captured-local",
                  "'" + symbol.name + "' is declared in an enclosing block and cannot be "
                  "used inside a function or method",
                  span);
        }
    }

    bool checkImplicitMember(const Symbol& member, const Span& span)
    {
        if (currentClass_ < 0 || member.owner != currentClass_) {
            error("member-out-of-scope",
                  "'" + table_.qualifiedName(member.id) +
                  "' is a member of another class and cannot be used here by its plain name",
                  span);
            return false;
        }
        return true;
    }

    // The object variable named by `name`, or -1 after reporting why not.
    int resolveObject(const std::string& name, const Span& span)
    {
        const int id = table_.lookup(name);
        if (id < 0) {
            error("undeclared-object", "undeclared object '" + name + "'", span);
            return -1;
        }
        const Symbol& symbol = table_.at(id);
        switch (symbol.kind) {
        case SymbolKind::Variable:
        case SymbolKind::Constant:
        case SymbolKind::Parameter:
        case SymbolKind::Object:
            checkCapture(id, span);
            if (symbol.type.isError()) {
                return -1;
            }
            if (symbol.type.base != BaseType::Object) {
                error("not-an-object",
                      "'" + name + "' is not an object (its type is " +
                      typeName(symbol.type) + ")",
                      span);
                return -1;
            }
            return id;
        default:
            error("not-an-object",
                  "'" + name + "' is a " + symbolKindName(symbol.kind) + ", not an object", span);
            return -1;
        }
    }

    int memberOf(int classId, const std::string& name) const
    {
        const ClassInfo& info = table_.classInfo(classId);
        auto found = info.members.find(name);
        return found == info.members.end() ? -1 : found->second;
    }

    // An attribute of the class, or -1 after reporting why not.
    int resolveField(int classId, const std::string& name, const Span& span, bool asTarget)
    {
        const int member = memberOf(classId, name);
        const std::string className = table_.at(classId).name;
        if (member < 0) {
            error("unknown-attribute",
                  "class '" + className + "' has no attribute '" + name + "'", span);
            return -1;
        }
        if (table_.at(member).kind == SymbolKind::Method) {
            error("method-as-attribute",
                  asTarget ? "cannot assign to method '" + className + "." + name + "'"
                           : "'" + className + "." + name +
                             "' is a method; call it with '()'",
                  span);
            return -1;
        }
        return member;
    }

    // A method of the class, or -1 after reporting why not.
    int resolveMethod(int classId, const std::string& name, const Span& span)
    {
        const int member = memberOf(classId, name);
        const std::string className = table_.at(classId).name;
        if (member < 0) {
            error("unknown-method",
                  "class '" + className + "' has no method '" + name + "'", span);
            return -1;
        }
        if (table_.at(member).kind != SymbolKind::Method) {
            error("attribute-as-method",
                  "'" + className + "." + name + "' is an attribute, not a method", span);
            return -1;
        }
        return member;
    }

    // Resolves a variable, constant, parameter, object or attribute reference.
    Type analyzeReference(Reference& ref, bool asTarget)
    {
        Type result = makeType(BaseType::Error);

        switch (ref.kind) {
        case RefKind::Name: {
            const int id = table_.lookup(ref.name);
            if (id < 0) {
                error("undeclared-variable", "undeclared variable '" + ref.name + "'", ref.span);
                break;
            }
            const Symbol& symbol = table_.at(id);
            switch (symbol.kind) {
            case SymbolKind::Variable:
            case SymbolKind::Constant:
            case SymbolKind::Parameter:
            case SymbolKind::Object:
                checkCapture(id, ref.span);
                ref.symbol = id;
                result = symbol.type;
                break;
            case SymbolKind::Field:
                if (checkImplicitMember(symbol, ref.span)) {
                    ref.symbol = id;
                    ref.memberSymbol = id;
                    ref.implicitMember = true;
                    result = symbol.type;
                }
                break;
            case SymbolKind::Method:
                error("method-as-variable",
                      asTarget ? "cannot assign to method '" + ref.name + "'"
                               : "'" + ref.name + "' is a method; call it with '()'",
                      ref.span);
                break;
            case SymbolKind::Function:
                error("function-as-variable",
                      "'" + ref.name + "' is a function, not a variable", ref.span);
                break;
            case SymbolKind::Class:
                error("class-as-variable",
                      "'" + ref.name + "' is a class, not a variable", ref.span);
                break;
            case SymbolKind::Constructor:
                break;
            }
            break;
        }
        case RefKind::Member: {
            const int object = resolveObject(ref.name, ref.nameSpan);
            if (object < 0) {
                break;
            }
            ref.symbol = object;
            const int member = resolveField(table_.at(object).type.classId, ref.member,
                                            ref.memberSpan, asTarget);
            if (member >= 0) {
                ref.memberSymbol = member;
                result = table_.at(member).type;
            }
            break;
        }
        case RefKind::ThisMember: {
            if (currentClass_ < 0) {
                error("invalid-this",
                      "'this' can only be used inside a method or constructor", ref.nameSpan);
                break;
            }
            const int member = resolveField(currentClass_, ref.member, ref.memberSpan, asTarget);
            if (member >= 0) {
                ref.memberSymbol = member;
                result = table_.at(member).type;
            }
            break;
        }
        }

        ref.type = result;
        return result;
    }

    // ---- expressions -------------------------------------------------------

    bool coerceTo(const ExprPtr& expr, const Type& target, const std::string& what)
    {
        const Type from = expr->type;
        if (from.isError() || target.isError()) {
            return true;
        }
        if (from == target) {
            return true;
        }
        if (from.base == BaseType::Int && target.base == BaseType::Float) {
            expr->widen = true;
            return true;
        }
        error("type-mismatch",
              "type mismatch in " + what + ": expected " + typeName(target) + ", got " +
              typeName(from),
              expr->span);
        return false;
    }

    void checkArguments(std::vector<ExprPtr>& args, int callee,
                        const std::string& what, const Span& span)
    {
        const Symbol& symbol = table_.at(callee);
        const std::size_t maximum = symbol.paramTypes.size();
        const std::size_t minimum = symbol.requiredParams;
        if (args.size() > maximum || (symbol.validDefaults && args.size() < minimum)) {
            const std::string expected = minimum == maximum ? std::to_string(maximum)
                : std::to_string(minimum) + " to " + std::to_string(maximum);
            error("argument-count",
                  "wrong number of arguments in " + what + ": expected " +
                  expected + ", got " + std::to_string(args.size()), span);
            return;
        }
        for (std::size_t i = 0; i < args.size(); ++i) {
            coerceTo(args[i], symbol.paramTypes[i],
                     "argument " + std::to_string(i + 1) + " of " + what);
        }

        // The declaration already validated and annotated each closed default.
        // Append only omitted parameters, preserving explicit argument order.
        // The later flow and IR passes can consume the complete argument list.
        if (symbol.validDefaults) {
            for (std::size_t i = args.size(); i < maximum; ++i) {
                args.push_back(symbol.paramDefaults[i]);
            }
        }
    }

    Type analyzeCall(Expr& expr)
    {
        Reference& ref = expr.ref;
        int callee = -1;
        std::string what;

        switch (ref.kind) {
        case RefKind::Name: {
            const int id = table_.lookup(ref.name);
            if (id < 0) {
                error("undeclared-function",
                      "call to undeclared function '" + ref.name + "'", ref.span);
                break;
            }
            const Symbol& symbol = table_.at(id);
            if (symbol.kind == SymbolKind::Function) {
                callee = id;
                ref.symbol = id;
                what = "call to '" + ref.name + "'";
            } else if (symbol.kind == SymbolKind::Method) {
                if (checkImplicitMember(symbol, ref.span)) {
                    callee = id;
                    ref.symbol = id;
                    ref.memberSymbol = id;
                    ref.implicitMember = true;
                    what = "call to '" + table_.qualifiedName(id) + "'";
                }
            } else if (symbol.kind == SymbolKind::Class) {
                error("class-as-function",
                      "'" + ref.name + "' is a class; declare an object with '" + ref.name +
                      " name;'",
                      ref.span);
            } else if (symbol.kind == SymbolKind::Field) {
                error("attribute-as-method",
                      "'" + ref.name + "' is an attribute, not a function", ref.span);
            } else {
                error("not-a-function", "'" + ref.name + "' is not a function", ref.span);
            }
            break;
        }
        case RefKind::Member: {
            const int object = resolveObject(ref.name, ref.nameSpan);
            if (object < 0) {
                break;
            }
            ref.symbol = object;
            const int method = resolveMethod(table_.at(object).type.classId, ref.member,
                                             ref.memberSpan);
            if (method >= 0) {
                callee = method;
                ref.memberSymbol = method;
                what = "call to '" + table_.qualifiedName(method) + "'";
            }
            break;
        }
        case RefKind::ThisMember: {
            if (currentClass_ < 0) {
                error("invalid-this",
                      "'this' can only be used inside a method or constructor", ref.nameSpan);
                break;
            }
            const int method = resolveMethod(currentClass_, ref.member, ref.memberSpan);
            if (method >= 0) {
                callee = method;
                ref.memberSymbol = method;
                what = "call to '" + table_.qualifiedName(method) + "'";
            }
            break;
        }
        }

        for (auto& arg : expr.args) {
            analyzeValue(arg);
        }

        Type result = makeType(BaseType::Error);
        if (callee >= 0) {
            checkArguments(expr.args, callee, what, expr.span);
            result = table_.at(callee).type;
        }
        ref.type = result;
        return result;
    }

    void checkIntLiteral(Expr& expr, bool negated)
    {
        unsigned long long magnitude = 0;
        const bool fits = parseMagnitude(expr.text, magnitude) &&
                          (magnitude <= 2147483647ULL || (negated && magnitude == 2147483648ULL));
        if (!fits) {
            error("literal-out-of-range",
                  "integer literal '" + expr.text + "' is out of range for int", expr.span);
        }
    }

    void checkFloatLiteral(Expr& expr)
    {
        const double value = std::strtod(expr.text.c_str(), nullptr);
        if (!std::isfinite(value)) {
            error("literal-out-of-range",
                  "floating-point literal '" + expr.text + "' is out of range", expr.span);
        }
    }

    // Analyzes an expression that must produce a value (not void).
    Type analyzeValue(ExprPtr& expr)
    {
        analyzeExpr(*expr);
        if (expr->type.base == BaseType::Void) {
            error("void-value", "a call that returns no value cannot be used as a value",
                  expr->span);
            expr->type = makeType(BaseType::Error);
        }
        return expr->type;
    }

    Type analyzeExpr(Expr& expr)
    {
        switch (expr.kind) {
        case ExprKind::IntLit:
            checkIntLiteral(expr, false);
            expr.type = makeType(BaseType::Int);
            break;
        case ExprKind::FloatLit:
            checkFloatLiteral(expr);
            expr.type = makeType(BaseType::Float);
            break;
        case ExprKind::BoolLit:
            expr.type = makeType(BaseType::Bool);
            break;
        case ExprKind::StringLit:
            expr.type = makeType(BaseType::String);
            break;
        case ExprKind::CharLit:
            expr.type = makeType(BaseType::Char);
            break;
        case ExprKind::Ref:
            expr.type = analyzeReference(expr.ref, false);
            break;
        case ExprKind::Call:
            expr.type = analyzeCall(expr);
            break;
        case ExprKind::Update:
            expr.type = analyzeUpdate(expr);
            break;
        case ExprKind::Unary:
            expr.type = analyzeUnary(expr);
            break;
        case ExprKind::Binary:
            expr.type = analyzeBinary(expr);
            break;
        case ExprKind::Error:
            expr.type = makeType(BaseType::Error);
            break;
        }
        return expr.type;
    }

    Type analyzeUnary(Expr& expr)
    {
        Type operand;
        if (expr.unaryOp == UnaryOp::Minus && expr.lhs->kind == ExprKind::IntLit) {
            checkIntLiteral(*expr.lhs, true);
            expr.lhs->type = makeType(BaseType::Int);
            operand = expr.lhs->type;
        } else {
            operand = analyzeValue(expr.lhs);
        }

        if (operand.isError()) {
            return expr.unaryOp == UnaryOp::Not ? makeType(BaseType::Bool) : operand;
        }

        if (expr.unaryOp == UnaryOp::Not) {
            if (operand.base != BaseType::Bool) {
                error("operand-type",
                      "operator '!' requires a bool operand, got " + typeName(operand),
                      expr.lhs->span);
            }
            return makeType(BaseType::Bool);
        }

        if (!operand.isNumeric()) {
            error("operand-type",
                  std::string("operator '") + (expr.unaryOp == UnaryOp::Minus ? "-" : "+") +
                  "' requires a numeric operand, got " + typeName(operand),
                  expr.lhs->span);
            return makeType(BaseType::Error);
        }
        return operand;
    }

    // Both operands numeric: widen the int side when the other is float.
    // Returns the common numeric type.
    Type unifyNumeric(Expr& expr)
    {
        const Type left = expr.lhs->type;
        const Type right = expr.rhs->type;
        if (left.base == BaseType::Float && right.base == BaseType::Int) {
            expr.rhs->widen = true;
            return makeType(BaseType::Float);
        }
        if (left.base == BaseType::Int && right.base == BaseType::Float) {
            expr.lhs->widen = true;
            return makeType(BaseType::Float);
        }
        return left;
    }

    Type analyzeBinary(Expr& expr)
    {
        const Type left = analyzeValue(expr.lhs);
        const Type right = analyzeValue(expr.rhs);
        const BinaryOp op = expr.binaryOp;
        const bool comparison = op == BinaryOp::Lt || op == BinaryOp::Gt ||
                                op == BinaryOp::Le || op == BinaryOp::Ge ||
                                op == BinaryOp::Eq || op == BinaryOp::Ne;
        const bool logical = op == BinaryOp::And || op == BinaryOp::Or;

        // Comparisons and logic always produce bool so conditions stay quiet.
        const Type fallback = (comparison || logical) ? makeType(BaseType::Bool)
                                                      : makeType(BaseType::Error);
        if (left.isError() || right.isError()) {
            return fallback;
        }

        const std::string text = binaryOpText(op);
        const std::string operands = typeName(left) + " and " + typeName(right);

        if (logical) {
            if (left.base != BaseType::Bool || right.base != BaseType::Bool) {
                error("operand-type",
                      "operator '" + text + "' requires bool operands, got " + operands,
                      expr.span);
            }
            return makeType(BaseType::Bool);
        }

        if (op == BinaryOp::Eq || op == BinaryOp::Ne) {
            if (left.isNumeric() && right.isNumeric()) {
                unifyNumeric(expr);
            } else if (!(left == right && isPrimitive(left))) {
                error("operand-type",
                      "operator '" + text + "' cannot compare " + operands, expr.span);
            }
            return makeType(BaseType::Bool);
        }

        if (comparison) {
            if (left.base == BaseType::Char && right.base == BaseType::Char) {
                return makeType(BaseType::Bool);
            }
            if (!left.isNumeric() || !right.isNumeric()) {
                error("operand-type",
                      "operator '" + text + "' requires numeric operands or two characters, got " + operands,
                      expr.span);
            } else {
                unifyNumeric(expr);
            }
            return makeType(BaseType::Bool);
        }

        if (op == BinaryOp::Mod) {
            if (left.base != BaseType::Int || right.base != BaseType::Int) {
                error("operand-type",
                      "operator '%' requires int operands, got " + operands, expr.span);
                return makeType(BaseType::Error);
            }
            return makeType(BaseType::Int);
        }

        // + - * /
        if (!left.isNumeric() || !right.isNumeric()) {
            if (op == BinaryOp::Add && left.base == BaseType::String &&
                right.base == BaseType::String) {
                error("operand-type", "string concatenation is not supported", expr.span);
            } else {
                error("operand-type",
                      "operator '" + text + "' requires numeric operands, got " + operands,
                      expr.span);
            }
            return makeType(BaseType::Error);
        }
        return unifyNumeric(expr);
    }

    void analyzeCondition(ExprPtr& expr, const std::string& what)
    {
        const Type type = analyzeValue(expr);
        if (!type.isError() && type.base != BaseType::Bool) {
            error("condition-type",
                  "condition of " + what + " must be bool, got " + typeName(type), expr->span);
        }
    }

    // ---- statements --------------------------------------------------------

    void analyzeStmts(std::vector<StmtPtr>& statements)
    {
        for (auto& stmt : statements) {
            analyzeStmt(stmt);
        }
    }

    void analyzeStmt(StmtPtr& stmtPtr)
    {
        if (!stmtPtr) {
            return;
        }
        Stmt& stmt = *stmtPtr;

        switch (stmt.kind) {
        case StmtKind::VarDecl:
        case StmtKind::ConstDecl:
            analyzeDeclaration(stmt);
            break;
        case StmtKind::ObjectDecl:
            analyzeObjectDeclaration(stmt);
            break;
        case StmtKind::Assign:
            analyzeAssignment(stmt);
            break;
        case StmtKind::Update:
            analyzeExpr(*stmt.expr);
            break;
        case StmtKind::CallStmt:
            analyzeExpr(*stmt.expr);
            break;
        case StmtKind::If:
            analyzeCondition(stmt.expr, "'if'");
            analyzeStmt(stmt.thenStmt);
            analyzeStmt(stmt.elseStmt);
            break;
        case StmtKind::While:
            analyzeCondition(stmt.expr, "'while'");
            ++loopDepth_;
            analyzeStmt(stmt.thenStmt);
            --loopDepth_;
            break;
        case StmtKind::DoWhile:
            ++loopDepth_;
            analyzeStmt(stmt.thenStmt);
            --loopDepth_;
            analyzeCondition(stmt.expr, "'do-while'");
            break;
        case StmtKind::RepeatUntil:
            ++loopDepth_;
            analyzeStmt(stmt.thenStmt);
            --loopDepth_;
            analyzeCondition(stmt.expr, "'repeat-until'");
            break;
        case StmtKind::For:
            analyzeFor(stmt);
            break;
        case StmtKind::Switch:
            analyzeSwitch(stmt);
            break;
        case StmtKind::Break:
            if (loopDepth_ == 0 && switchDepth_ == 0) {
                error("misplaced-break", "'break' outside of a loop or switch", stmt.span);
            }
            break;
        case StmtKind::Continue:
            if (loopDepth_ == 0) {
                error("misplaced-continue", "'continue' outside of a loop", stmt.span);
            }
            break;
        case StmtKind::Return:
            analyzeReturn(stmt);
            break;
        case StmtKind::Block:
            stmt.scope = table_.openScope("block");
            analyzeStmts(stmt.body);
            table_.closeScope();
            break;
        case StmtKind::ClassDef:
            analyzeClass(stmt);
            break;
        case StmtKind::FuncDef:
            analyzeFunction(stmt);
            break;
        case StmtKind::Empty:
        case StmtKind::Error:
            break;
        }
    }

    void analyzeDeclaration(Stmt& stmt)
    {
        const bool isConstant = stmt.kind == StmtKind::ConstDecl;
        const Type declared = makeType(stmt.declType);

        for (auto& declarator : stmt.declarators) {
            // The initializer is resolved before the name is declared, so a
            // shadowing declaration may read the outer binding of its own name.
            if (declarator.init) {
                analyzeValue(declarator.init);
                coerceTo(declarator.init, declared,
                         "initializer of '" + declarator.name + "'");
            }

            Symbol symbol;
            symbol.kind = isConstant ? SymbolKind::Constant : SymbolKind::Variable;
            symbol.name = declarator.name;
            symbol.span = declarator.span;
            symbol.type = declared;
            symbol.hasInitializer = declarator.init != nullptr;
            declarator.symbol = declareSymbol(std::move(symbol));
        }
    }

    void analyzeObjectDeclaration(Stmt& stmt)
    {
        int classId = -1;
        const int found = table_.lookup(stmt.className);
        if (found < 0) {
            error("unknown-class", "unknown class '" + stmt.className + "'", stmt.classSpan);
        } else if (table_.at(found).kind != SymbolKind::Class) {
            error("not-a-class", "'" + stmt.className + "' is not a class", stmt.classSpan);
        } else {
            classId = found;
        }
        stmt.classSymbol = classId;

        for (auto& arg : stmt.args) {
            analyzeValue(arg);
        }

        Symbol symbol;
        symbol.kind = SymbolKind::Object;
        symbol.name = stmt.objectName;
        symbol.span = stmt.nameSpan;
        symbol.type = classId >= 0 ? objectType(classId) : makeType(BaseType::Error);
        symbol.hasInitializer = true;
        stmt.objectSymbol = declareSymbol(std::move(symbol));

        if (classId < 0) {
            return;
        }

        const ClassInfo& info = table_.classInfo(classId);
        if (info.constructor >= 0) {
            stmt.ctorSymbol = info.constructor;
            checkArguments(stmt.args, info.constructor,
                           "constructor of class '" + stmt.className + "'", stmt.span);
        } else if (!stmt.args.empty()) {
            error("argument-count",
                  "class '" + stmt.className +
                  "' has no constructor and takes no arguments, got " +
                  std::to_string(stmt.args.size()),
                  stmt.span);
        }
    }

    void analyzeAssignment(Stmt& stmt)
    {
        const bool compound = stmt.assignOp != AssignOp::Assign;
        const Type target = analyzeTarget(stmt.ref);
        analyzeValue(stmt.expr);

        if (target.isError() || stmt.expr->type.isError()) {
            return;
        }

        const std::string name = describeTarget(stmt.ref);
        if (!compound) {
            coerceTo(stmt.expr, target, "assignment to '" + name + "'");
            return;
        }

        const std::string op = assignOpText(stmt.assignOp);
        const Type value = stmt.expr->type;
        if (stmt.assignOp == AssignOp::Mod) {
            if (target.base != BaseType::Int || value.base != BaseType::Int) {
                error("operand-type",
                      "operator '%=' requires int operands, got " + typeName(target) +
                      " and " + typeName(value),
                      stmt.span);
            }
            return;
        }
        if (!target.isNumeric() || !value.isNumeric()) {
            error("operand-type",
                  "operator '" + op + "' requires numeric operands, got " + typeName(target) +
                  " and " + typeName(value),
                  stmt.span);
            return;
        }
        if (target.base == BaseType::Int && value.base == BaseType::Float) {
            error("type-mismatch",
                  "type mismatch in assignment to '" + name + "': expected int, got float",
                  stmt.expr->span);
        } else if (target.base == BaseType::Float && value.base == BaseType::Int) {
            stmt.expr->widen = true;
        }
    }

    Type analyzeUpdate(Expr& expr)
    {
        const Type target = analyzeTarget(expr.ref);
        if (!target.isError() && !target.isNumeric()) {
            error("operand-type",
                  std::string("operator '") + (expr.increment ? "++" : "--") +
                  "' requires a numeric variable, got " + typeName(target),
                  expr.span);
            return makeType(BaseType::Error);
        }
        return target;
    }

    std::string describeTarget(const Reference& ref) const
    {
        switch (ref.kind) {
        case RefKind::Name: return ref.name;
        case RefKind::Member: return ref.name + "." + ref.member;
        case RefKind::ThisMember: return "this." + ref.member;
        }
        return ref.name;
    }

    // Resolves an assignment or update target and rejects things that cannot
    // be written (constants, objects).
    Type analyzeTarget(Reference& ref)
    {
        Type type = analyzeReference(ref, true);
        if (type.isError()) {
            return type;
        }

        if (ref.kind == RefKind::Name && !ref.implicitMember && ref.symbol >= 0) {
            const Symbol& symbol = table_.at(ref.symbol);
            if (symbol.kind == SymbolKind::Constant) {
                error("constant-write", "cannot modify constant '" + ref.name + "'", ref.span);
                return makeType(BaseType::Error);
            }
            if (symbol.kind == SymbolKind::Object) {
                error("object-assignment",
                      "cannot assign to object '" + ref.name + "'", ref.span);
                return makeType(BaseType::Error);
            }
        }
        return type;
    }

    void analyzeFor(Stmt& stmt)
    {
        stmt.scope = table_.openScope("for");
        analyzeStmt(stmt.init);
        if (stmt.expr) {
            analyzeCondition(stmt.expr, "'for'");
        }
        analyzeStmt(stmt.update);
        ++loopDepth_;
        analyzeStmt(stmt.thenStmt);
        --loopDepth_;
        table_.closeScope();
    }

    void analyzeSwitch(Stmt& stmt)
    {
        const Type selector = analyzeValue(stmt.expr);
        if (!selector.isError() && selector.base != BaseType::Int) {
            error("switch-type",
                  "switch expression must be int, got " + typeName(selector), stmt.expr->span);
        }

        stmt.scope = table_.openScope("switch");
        ++switchDepth_;

        std::map<long long, bool> seen;
        for (auto& section : stmt.cases) {
            if (!section.isDefault) {
                analyzeCaseLabel(section, seen);
            }
            analyzeStmts(section.body);
        }

        --switchDepth_;
        table_.closeScope();
    }

    void analyzeCaseLabel(SwitchCase& section, std::map<long long, bool>& seen)
    {
        std::string digits = section.text;
        bool negative = false;
        if (!digits.empty() && (digits[0] == '+' || digits[0] == '-')) {
            negative = digits[0] == '-';
            digits.erase(0, 1);
        }

        unsigned long long magnitude = 0;
        const bool fits = parseMagnitude(digits, magnitude) &&
                          (magnitude <= 2147483647ULL || (negative && magnitude == 2147483648ULL));
        if (!fits) {
            error("literal-out-of-range",
                  "case label '" + section.text + "' is out of range for int", section.span);
            return;
        }

        const long long value = negative ? -static_cast<long long>(magnitude)
                                         : static_cast<long long>(magnitude);
        section.value = value;
        if (!seen.emplace(value, true).second) {
            error("duplicate-case",
                  "duplicate case value " + std::to_string(value), section.span);
        }
    }

    void analyzeReturn(Stmt& stmt)
    {
        if (stmt.expr) {
            analyzeValue(stmt.expr);
        }

        if (!inCallable_) {
            error("invalid-return", "'return' outside of a function", stmt.span);
            return;
        }

        if (inConstructor_) {
            if (stmt.expr) {
                error("invalid-return", "a constructor cannot return a value", stmt.span);
            }
            return;
        }

        if (returnType_.base == BaseType::Void) {
            if (stmt.expr) {
                error("invalid-return",
                      "void function '" + callableName_ + "' cannot return a value",
                      stmt.expr->span);
            }
            return;
        }

        if (!stmt.expr) {
            error("invalid-return",
                  "function '" + callableName_ + "' must return a " + typeName(returnType_) +
                  " value",
                  stmt.span);
            return;
        }
        coerceTo(stmt.expr, returnType_, "return value of '" + callableName_ + "'");
    }

    // ---- functions and classes ---------------------------------------------

    // Default expressions contain only literals and pure operators. References,
    // calls and updates would otherwise acquire an ambiguous caller/callee scope
    // or hidden side effects when the argument is omitted.
    static bool isClosedDefault(const ExprPtr& expr)
    {
        if (!expr) {
            return false;
        }
        switch (expr->kind) {
        case ExprKind::IntLit:
        case ExprKind::FloatLit:
        case ExprKind::BoolLit:
        case ExprKind::StringLit:
        case ExprKind::CharLit:
            return true;
        case ExprKind::Unary:
            return isClosedDefault(expr->lhs);
        case ExprKind::Binary:
            return isClosedDefault(expr->lhs) && isClosedDefault(expr->rhs);
        default:
            return false;
        }
    }

    void buildParameterSignature(Symbol& symbol, std::vector<Param>& params)
    {
        symbol.requiredParams = params.size();
        bool seenDefault = false;
        for (std::size_t i = 0; i < params.size(); ++i) {
            Param& param = params[i];
            const Type type = makeType(param.type);
            symbol.paramTypes.push_back(type);
            symbol.paramDefaults.push_back(param.defaultValue);

            if (!param.defaultValue) {
                if (seenDefault) {
                    error("parameter-default-order",
                          "required parameter '" + param.name + "' follows a default parameter",
                          param.span);
                    symbol.validDefaults = false;
                }
                continue;
            }
            if (!seenDefault) {
                symbol.requiredParams = i;
                seenDefault = true;
            }

            if (!isClosedDefault(param.defaultValue)) {
                error("invalid-default-expression",
                      "default value of parameter '" + param.name +
                      "' must contain only literals and pure operators",
                      param.defaultValue->span);
                symbol.validDefaults = false;
                continue;
            }

            const std::size_t before = diag_.errorCount();
            analyzeValue(param.defaultValue);
            coerceTo(param.defaultValue, type, "default value of parameter '" + param.name + "'");
            if (diag_.errorCount() != before) {
                symbol.validDefaults = false;
            }
        }
    }

    void analyzeFunction(Stmt& stmt)
    {
        Symbol symbol;
        symbol.kind = SymbolKind::Function;
        symbol.name = stmt.funcName;
        symbol.span = stmt.nameSpanFunc;
        symbol.type = makeType(stmt.returnType);
        buildParameterSignature(symbol, stmt.params);
        symbol.hasInitializer = true;
        stmt.symbol = declareSymbol(std::move(symbol));

        analyzeCallableBody(stmt, -1);
    }

    void analyzeCallableBody(Stmt& stmt, int classId)
    {
        const int savedScope = table_.currentScope();
        const int savedClass = currentClass_;
        const int savedCallable = currentCallable_;
        const int savedCallableScope = callableScope_;
        const std::string savedName = callableName_;
        const bool savedInCallable = inCallable_;
        const bool savedInConstructor = inConstructor_;
        const Type savedReturn = returnType_;
        const int savedLoops = loopDepth_;
        const int savedSwitches = switchDepth_;

        const std::string kind =
            stmt.isConstructor ? "constructor" : (classId >= 0 ? "method" : "function");
        stmt.scope = table_.openScope(kind, stmt.funcName);

        currentClass_ = classId;
        currentCallable_ = stmt.symbol;
        callableScope_ = stmt.scope;
        callableName_ = classId >= 0 ? table_.at(classId).name + "." + stmt.funcName
                                     : stmt.funcName;
        inCallable_ = true;
        inConstructor_ = stmt.isConstructor;
        returnType_ = makeType(stmt.returnType);
        loopDepth_ = 0;
        switchDepth_ = 0;

        for (auto& param : stmt.params) {
            Symbol symbol;
            symbol.kind = SymbolKind::Parameter;
            symbol.name = param.name;
            symbol.span = param.span;
            symbol.type = makeType(param.type);
            symbol.owner = stmt.symbol;
            symbol.hasInitializer = true;
            param.symbol = declareSymbol(std::move(symbol));
            if (stmt.symbol >= 0) {
                table_.at(stmt.symbol).paramSymbols.push_back(param.symbol);
            }
        }

        analyzeStmts(stmt.body);

        currentClass_ = savedClass;
        currentCallable_ = savedCallable;
        callableScope_ = savedCallableScope;
        callableName_ = savedName;
        inCallable_ = savedInCallable;
        inConstructor_ = savedInConstructor;
        returnType_ = savedReturn;
        loopDepth_ = savedLoops;
        switchDepth_ = savedSwitches;
        table_.setCurrentScope(savedScope);
    }

    void analyzeClass(Stmt& stmt)
    {
        Symbol symbol;
        symbol.kind = SymbolKind::Class;
        symbol.name = stmt.className;
        symbol.span = stmt.nameSpan;
        symbol.hasInitializer = true;

        int existing = -1;
        const int classId = table_.declare(symbol, &existing);
        if (classId < 0) {
            if (table_.at(existing).kind == SymbolKind::Class) {
                error("duplicate-class",
                      "duplicate class declaration '" + stmt.className + "'", stmt.nameSpan);
            } else {
                error("duplicate-declaration",
                      "duplicate declaration of '" + stmt.className + "'", stmt.nameSpan);
            }
            return;
        }

        stmt.symbol = classId;
        table_.at(classId).type = objectType(classId);

        const int savedScope = table_.currentScope();
        stmt.scope = table_.openScope("class", stmt.className);
        ClassInfo& info = table_.createClass(classId, stmt.scope);

        // Pass 1: collect every member signature.
        for (auto& member : stmt.members) {
            if (member.isField) {
                registerField(info, classId, member.field);
            } else if (member.method && member.method->kind == StmtKind::FuncDef) {
                registerMethod(info, classId, stmt, *member.method);
            }
        }

        // Pass 2: analyze method and constructor bodies.
        for (auto& member : stmt.members) {
            if (!member.isField && member.method && member.method->kind == StmtKind::FuncDef) {
                analyzeCallableBody(*member.method, classId);
            }
        }

        table_.setCurrentScope(savedScope);
    }

    void registerField(ClassInfo& info, int classId, FieldDecl& field)
    {
        Symbol symbol;
        symbol.kind = SymbolKind::Field;
        symbol.name = field.name;
        symbol.span = field.span;
        symbol.type = makeType(field.type);
        symbol.owner = classId;
        symbol.hasInitializer = true;
        symbol.defaultText = defaultTextFor(field.type);

        if (field.hasInit) {
            checkFieldInitializer(field, symbol);
        }

        int existing = -1;
        const int id = table_.declare(symbol, &existing);
        if (id < 0) {
            error("duplicate-member",
                  "duplicate member '" + field.name + "' in class '" +
                  table_.at(classId).name + "'",
                  field.span);
            return;
        }
        field.symbol = id;
        info.fields.push_back(id);
        info.members[field.name] = id;
    }

    // Validates a literal attribute initializer and records its canonical text.
    void checkFieldInitializer(const FieldDecl& field, Symbol& symbol)
    {
        std::string text = field.initText;
        bool negative = false;
        if (!text.empty() && (text[0] == '+' || text[0] == '-')) {
            negative = text[0] == '-';
            text.erase(0, 1);
        }

        const BaseType literal = field.initType;
        const bool widen = literal == BaseType::Int && field.type == BaseType::Float;
        if (literal != field.type && !widen) {
            error("type-mismatch",
                  "type mismatch in initializer of attribute '" + field.name + "': expected " +
                  baseTypeName(field.type) + ", got " + baseTypeName(literal),
                  field.span);
            return;
        }

        if (literal == BaseType::Int) {
            unsigned long long magnitude = 0;
            const bool fits = parseMagnitude(text, magnitude) &&
                              (magnitude <= 2147483647ULL ||
                               (negative && magnitude == 2147483648ULL));
            if (!fits) {
                error("literal-out-of-range",
                      "integer literal '" + field.initText + "' is out of range for int",
                      field.span);
                return;
            }
            text = std::to_string(magnitude);
            if (widen) {
                text += ".0";
            }
            symbol.defaultText = (negative ? "-" : "") + text;
        } else if (literal == BaseType::Float) {
            symbol.defaultText = (negative ? "-" : "") + text;
        } else {
            symbol.defaultText = field.initText;
        }
    }

    void registerMethod(ClassInfo& info, int classId, const Stmt& classStmt, Stmt& method)
    {
        const std::string className = classStmt.className;

        Symbol symbol;
        symbol.name = method.funcName;
        symbol.span = method.nameSpanFunc;
        symbol.owner = classId;
        symbol.type = makeType(method.returnType);
        symbol.hasInitializer = true;
        buildParameterSignature(symbol, method.params);

        if (method.isConstructor) {
            symbol.kind = SymbolKind::Constructor;
            if (method.funcName != className) {
                error("constructor-name",
                      "constructor name '" + method.funcName + "' must match class name '" +
                      className + "'",
                      method.nameSpanFunc);
                return;
            }
            if (info.constructor >= 0) {
                error("duplicate-constructor",
                      "class '" + className + "' already declares a constructor",
                      method.nameSpanFunc);
                return;
            }
            const int id = table_.declare(symbol, nullptr, false);
            method.symbol = id;
            info.constructor = id;
            return;
        }

        symbol.kind = SymbolKind::Method;
        int existing = -1;
        const int id = table_.declare(symbol, &existing);
        if (id < 0) {
            error("duplicate-member",
                  "duplicate member '" + method.funcName + "' in class '" + className + "'",
                  method.nameSpanFunc);
            return;
        }
        method.symbol = id;
        info.methods.push_back(id);
        info.members[method.funcName] = id;
    }
};

} // namespace

void analyzeSemantics(Program& program, SymbolTable& table, DiagnosticCollector& diagnostics)
{
    Analyzer analyzer(program, table, diagnostics);
    analyzer.run();
}

} // namespace compiler
