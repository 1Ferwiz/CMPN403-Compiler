/*
 * Lowering of the analyzed AST into quadruples. See ir_generator.hpp and
 * docs/phase2/IR.md for the contract and the opcode table.
 */
#include "ir_generator.hpp"

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace compiler {

namespace {

struct JumpTargets {
    Operand breakLabel;
    Operand continueLabel;
    bool isSwitch = false;
};

class Generator {
public:
    Generator(Program& program, const SymbolTable& table, DiagnosticCollector& diagnostics)
        : program_(program), table_(table), diag_(diagnostics)
    {
    }

    ProgramIR run()
    {
        assignNames();
        for (auto& item : program_.items) {
            collect(item, false);
        }

        for (const auto* cls : classes_) {
            emitLayout(*cls);
        }

        beginRegion("main", "main", -1);
        span_ = Span();
        for (auto& item : program_.items) {
            genStmt(item);
        }

        for (auto* fn : callables_) {
            genCallable(*fn);
        }

        for (const auto& problem : verifyIr(ir_)) {
            diag_.error(Phase::Internal, "invalid-ir", "internal error: " + problem, Span());
        }
        return std::move(ir_);
    }

private:
    Program& program_;
    const SymbolTable& table_;
    DiagnosticCollector& diag_;

    ProgramIR ir_;
    std::vector<Quad>* out_ = nullptr;
    int temps_ = 0;
    int labels_ = 0;
    Span span_;
    int currentClass_ = -1;
    std::vector<JumpTargets> jumps_;

    std::vector<const Stmt*> classes_;
    std::vector<Stmt*> callables_;
    std::map<int, std::string> classNames_;
    std::map<int, std::string> callableNames_;

    // ---- naming and discovery ---------------------------------------------

    void assignNames()
    {
        std::map<std::string, int> seen;
        for (const auto& entry : table_.classes()) {
            const std::string base = table_.at(entry.first).name;
            const int count = ++seen[base];
            classNames_[entry.first] = count == 1 ? base : base + "#" + std::to_string(count);
        }

        std::map<std::string, int> callableSeen;
        for (const auto& symbol : table_.symbols()) {
            std::string name;
            if (symbol.kind == SymbolKind::Function) {
                name = symbol.name;
            } else if (symbol.kind == SymbolKind::Method ||
                       symbol.kind == SymbolKind::Constructor) {
                name = classNames_[symbol.owner] + "." + symbol.name;
            } else {
                continue;
            }
            const int count = ++callableSeen[name];
            callableNames_[symbol.id] = count == 1 ? name : name + "#" + std::to_string(count);
        }
    }

    void collect(const StmtPtr& stmt, bool insideCallableBody)
    {
        if (!stmt) {
            return;
        }
        switch (stmt->kind) {
        case StmtKind::FuncDef:
            if (stmt->symbol >= 0) {
                callables_.push_back(stmt.get());
            }
            for (const auto& child : stmt->body) {
                collect(child, true);
            }
            break;
        case StmtKind::ClassDef:
            if (stmt->symbol >= 0) {
                classes_.push_back(stmt.get());
                for (const auto& member : stmt->members) {
                    if (!member.isField) {
                        collect(member.method, insideCallableBody);
                    }
                }
            }
            break;
        case StmtKind::Block:
            for (const auto& child : stmt->body) {
                collect(child, insideCallableBody);
            }
            break;
        case StmtKind::If:
            collect(stmt->thenStmt, insideCallableBody);
            collect(stmt->elseStmt, insideCallableBody);
            break;
        case StmtKind::While:
        case StmtKind::DoWhile:
        case StmtKind::RepeatUntil:
        case StmtKind::For:
            collect(stmt->thenStmt, insideCallableBody);
            break;
        case StmtKind::Switch:
            for (const auto& section : stmt->cases) {
                for (const auto& child : section.body) {
                    collect(child, insideCallableBody);
                }
            }
            break;
        default:
            break;
        }
    }

    // ---- emission helpers --------------------------------------------------

    void beginRegion(const std::string& name, const std::string& kind, int symbol)
    {
        IrRegion region;
        region.name = name;
        region.kind = kind;
        region.symbol = symbol;
        ir_.regions.push_back(std::move(region));
        out_ = &ir_.regions.back().quads;
        temps_ = 0;
        labels_ = 0;
        jumps_.clear();
    }

    void emit(Opcode op, Operand a = Operand::none(), Operand b = Operand::none(),
              Operand result = Operand::none())
    {
        Quad quad;
        quad.op = op;
        quad.a = std::move(a);
        quad.b = std::move(b);
        quad.result = std::move(result);
        quad.span = span_;
        out_->push_back(std::move(quad));
    }

    Operand newTemp() { return Operand::make(OperandKind::Temp, "t" + std::to_string(++temps_)); }
    Operand newLabel() { return Operand::make(OperandKind::Label, "L" + std::to_string(++labels_)); }

    void emitLabel(const Operand& label) { emit(Opcode::LABEL, Operand::none(), Operand::none(), label); }
    void emitJump(const Operand& label) { emit(Opcode::JMP, Operand::none(), Operand::none(), label); }

    Operand symbolOperand(int id) const
    {
        return Operand::make(OperandKind::Symbol, table_.displayName(id), id);
    }

    static Operand thisOperand() { return Operand::make(OperandKind::Symbol, "this"); }

    static Operand slot(int n) { return Operand::make(OperandKind::Slot, std::to_string(n)); }
    static Operand count(int n) { return Operand::make(OperandKind::Count, std::to_string(n)); }

    Operand memberOperand(int member) const
    {
        const Symbol& symbol = table_.at(member);
        return Operand::make(OperandKind::Member, classNames_.at(symbol.owner) + "." + symbol.name,
                             member);
    }

    Operand classOperand(int classId) const
    {
        return Operand::make(OperandKind::Class, classNames_.at(classId), classId);
    }

    Operand callableOperand(int callee) const
    {
        const Symbol& symbol = table_.at(callee);
        if (symbol.kind == SymbolKind::Function) {
            return Operand::make(OperandKind::Symbol, callableNames_.at(callee), callee);
        }
        return Operand::make(OperandKind::Member, callableNames_.at(callee), callee);
    }

    static Operand literal(BaseType type, const std::string& text)
    {
        OperandKind kind = OperandKind::String;
        switch (type) {
        case BaseType::Int: kind = OperandKind::Int; break;
        case BaseType::Float: kind = OperandKind::Float; break;
        case BaseType::Bool: kind = OperandKind::Bool; break;
        case BaseType::Char: kind = OperandKind::Char; break;
        default: break;
        }
        return Operand::make(kind, text);
    }

    Operand copyToTemp(const Operand& value)
    {
        const Operand temp = newTemp();
        emit(Opcode::ASSIGN, value, Operand::none(), temp);
        return temp;
    }

    static bool isVariable(const Operand& operand)
    {
        return operand.kind == OperandKind::Symbol && operand.id >= 0;
    }

    static bool mayMutate(const ExprPtr& expr)
    {
        if (!expr) {
            return false;
        }
        switch (expr->kind) {
        case ExprKind::Call:
        case ExprKind::Update: return true;
        case ExprKind::Unary: return mayMutate(expr->lhs);
        case ExprKind::Binary: return mayMutate(expr->lhs) || mayMutate(expr->rhs);
        default: return false;
        }
    }

    // ---- layout and callable regions ---------------------------------------

    void emitLayout(const Stmt& cls)
    {
        span_ = cls.span;
        emitInto(ir_.layout, Opcode::CLASS, classOperand(cls.symbol), Operand::none(),
                 Operand::none());
        const ClassInfo& info = table_.classInfo(cls.symbol);
        for (int field : info.fields) {
            const Symbol& symbol = table_.at(field);
            emitInto(ir_.layout, Opcode::FIELD, memberOperand(field),
                     literal(symbol.type.base, symbol.defaultText), classOperand(cls.symbol));
        }
    }

    void emitInto(std::vector<Quad>& target, Opcode op, Operand a, Operand b, Operand result)
    {
        Quad quad;
        quad.op = op;
        quad.a = std::move(a);
        quad.b = std::move(b);
        quad.result = std::move(result);
        quad.span = span_;
        target.push_back(std::move(quad));
    }

    void genCallable(Stmt& fn)
    {
        const Symbol& symbol = table_.at(fn.symbol);
        const bool member = symbol.kind == SymbolKind::Method ||
                            symbol.kind == SymbolKind::Constructor;
        const std::string kind = symbol.kind == SymbolKind::Constructor
                                     ? "constructor"
                                     : (member ? "method" : "function");
        beginRegion(callableNames_.at(fn.symbol), kind, fn.symbol);
        span_ = fn.span;
        currentClass_ = member ? symbol.owner : -1;

        int slotNumber = 0;
        if (member) {
            emit(Opcode::PARAM, slot(slotNumber++), Operand::none(), thisOperand());
        }
        for (const auto& param : fn.params) {
            emit(Opcode::PARAM, slot(slotNumber++), Operand::none(), symbolOperand(param.symbol));
        }

        for (auto& stmt : fn.body) {
            genStmt(stmt);
        }

        const bool returnsNothing = fn.isConstructor || fn.returnType == BaseType::Void;
        if (returnsNothing && (out_->empty() || out_->back().op != Opcode::RET)) {
            emit(Opcode::RET);
        }
        currentClass_ = -1;
    }

    // ---- expressions -------------------------------------------------------

    Operand receiverOf(const Reference& ref) const
    {
        return ref.kind == RefKind::Member ? symbolOperand(ref.symbol) : thisOperand();
    }

    static Opcode binaryOpcode(BinaryOp op)
    {
        switch (op) {
        case BinaryOp::Add: return Opcode::ADD;
        case BinaryOp::Sub: return Opcode::SUB;
        case BinaryOp::Mul: return Opcode::MUL;
        case BinaryOp::Div: return Opcode::DIV;
        case BinaryOp::Mod: return Opcode::MOD;
        case BinaryOp::Lt: return Opcode::LT;
        case BinaryOp::Gt: return Opcode::GT;
        case BinaryOp::Le: return Opcode::LE;
        case BinaryOp::Ge: return Opcode::GE;
        case BinaryOp::Eq: return Opcode::EQ;
        default: return Opcode::NE;
        }
    }

    static Opcode compoundOpcode(AssignOp op)
    {
        switch (op) {
        case AssignOp::Add: return Opcode::ADD;
        case AssignOp::Sub: return Opcode::SUB;
        case AssignOp::Mul: return Opcode::MUL;
        case AssignOp::Div: return Opcode::DIV;
        default: return Opcode::MOD;
        }
    }

    // Evaluates an expression to an operand, converting int to float where
    // semantic analysis marked the node.
    Operand genExpr(const ExprPtr& expr)
    {
        const Operand value = genExprRaw(*expr);
        if (expr->widen) {
            const Operand converted = newTemp();
            emit(Opcode::I2F, value, Operand::none(), converted);
            return converted;
        }
        return value;
    }

    Operand genExprRaw(const Expr& expr)
    {
        switch (expr.kind) {
        case ExprKind::IntLit:
            return Operand::make(OperandKind::Int, std::to_string(std::stoll(expr.text)));
        case ExprKind::FloatLit:
            return Operand::make(OperandKind::Float, expr.text);
        case ExprKind::BoolLit:
            return Operand::make(OperandKind::Bool, expr.text);
        case ExprKind::StringLit:
            return Operand::make(OperandKind::String, expr.text);
        case ExprKind::CharLit:
            return Operand::make(OperandKind::Char, expr.text);
        case ExprKind::Ref:
            return genLoad(expr.ref);
        case ExprKind::Call:
            return genCall(expr);
        case ExprKind::Update:
            return genUpdate(expr, true);
        case ExprKind::Unary:
            return genUnary(expr);
        case ExprKind::Binary:
            return genBinary(expr);
        case ExprKind::Error:
            break;
        }
        return Operand::none();
    }

    // Value of a variable or attribute.
    Operand genLoad(const Reference& ref)
    {
        if (ref.kind == RefKind::Name && !ref.implicitMember) {
            return symbolOperand(ref.symbol);
        }
        const Operand result = newTemp();
        emit(Opcode::LOAD_FIELD, receiverOf(ref), memberOperand(ref.memberSymbol), result);
        return result;
    }

    Operand genUnary(const Expr& expr)
    {
        const Operand operand = genExpr(expr.lhs);
        switch (expr.unaryOp) {
        case UnaryOp::Plus:
            return operand;
        case UnaryOp::Minus:
            if (operand.kind == OperandKind::Int || operand.kind == OperandKind::Float) {
                const bool negative = !operand.text.empty() && operand.text[0] == '-';
                return Operand::make(operand.kind,
                                     negative ? operand.text.substr(1) : "-" + operand.text);
            }
            return emitUnary(Opcode::NEG, operand);
        case UnaryOp::Not:
            return emitUnary(Opcode::NOT, operand);
        }
        return operand;
    }

    Operand emitUnary(Opcode op, const Operand& operand)
    {
        const Operand result = newTemp();
        emit(op, operand, Operand::none(), result);
        return result;
    }

    Operand genBinary(const Expr& expr)
    {
        if (expr.binaryOp == BinaryOp::And || expr.binaryOp == BinaryOp::Or) {
            return genShortCircuit(expr);
        }

        Operand left = genExpr(expr.lhs);
        // A later call or update could change the variable the left operand names.
        if (isVariable(left) && mayMutate(expr.rhs)) {
            left = copyToTemp(left);
        }
        const Operand right = genExpr(expr.rhs);
        const Operand result = newTemp();
        emit(binaryOpcode(expr.binaryOp), left, right, result);
        return result;
    }

    Operand genShortCircuit(const Expr& expr)
    {
        const bool isAnd = expr.binaryOp == BinaryOp::And;
        const Operand result = newTemp();
        const Operand shortLabel = newLabel();
        const Operand endLabel = newLabel();

        const Operand left = genExpr(expr.lhs);
        emit(isAnd ? Opcode::JMP_IF_FALSE : Opcode::JMP_IF_TRUE, left, Operand::none(),
             shortLabel);
        const Operand right = genExpr(expr.rhs);
        emit(Opcode::ASSIGN, right, Operand::none(), result);
        emitJump(endLabel);
        emitLabel(shortLabel);
        emit(Opcode::ASSIGN, Operand::make(OperandKind::Bool, isAnd ? "false" : "true"),
             Operand::none(), result);
        emitLabel(endLabel);
        return result;
    }

    Operand genCall(const Expr& expr)
    {
        const Reference& ref = expr.ref;
        const int callee = (ref.kind == RefKind::Name && !ref.implicitMember) ? ref.symbol
                                                                              : ref.memberSymbol;
        const Symbol& symbol = table_.at(callee);
        const bool isMethod = symbol.kind == SymbolKind::Method;

        Operand receiver;
        if (isMethod) {
            receiver = receiverOf(ref);
        }

        std::vector<Operand> values = genArguments(expr.args);

        int slotNumber = 0;
        if (isMethod) {
            emit(Opcode::ARG, receiver, slot(slotNumber++));
        }
        for (const auto& value : values) {
            emit(Opcode::ARG, value, slot(slotNumber++));
        }

        Operand result;
        if (symbol.type.base != BaseType::Void) {
            result = newTemp();
        }
        emit(isMethod ? Opcode::CALL_METHOD : Opcode::CALL, callableOperand(callee),
             count(slotNumber), result);
        return result;
    }

    // Evaluates arguments left to right, keeping an earlier variable's value
    // when a later argument can change it through a call or update.
    std::vector<Operand> genArguments(const std::vector<ExprPtr>& args)
    {
        std::vector<Operand> values;
        for (std::size_t i = 0; i < args.size(); ++i) {
            Operand value = genExpr(args[i]);
            if (isVariable(value)) {
                for (std::size_t j = i + 1; j < args.size(); ++j) {
                    if (mayMutate(args[j])) {
                        value = copyToTemp(value);
                        break;
                    }
                }
            }
            values.push_back(value);
        }
        return values;
    }

    // ---- statements --------------------------------------------------------

    void genStmts(std::vector<StmtPtr>& statements)
    {
        for (auto& stmt : statements) {
            genStmt(stmt);
        }
    }

    void genStmt(StmtPtr& stmtPtr)
    {
        if (!stmtPtr) {
            return;
        }
        Stmt& stmt = *stmtPtr;
        span_ = stmt.span;

        switch (stmt.kind) {
        case StmtKind::VarDecl:
        case StmtKind::ConstDecl:
            for (auto& declarator : stmt.declarators) {
                if (declarator.init && declarator.symbol >= 0) {
                    const Operand value = genExpr(declarator.init);
                    emit(Opcode::ASSIGN, value, Operand::none(), symbolOperand(declarator.symbol));
                }
            }
            break;
        case StmtKind::ObjectDecl:
            genObjectDeclaration(stmt);
            break;
        case StmtKind::Assign:
            genAssign(stmt);
            break;
        case StmtKind::Update:
            genUpdate(*stmt.expr, false);
            break;
        case StmtKind::CallStmt:
            genExpr(stmt.expr);
            break;
        case StmtKind::If:
            genIf(stmt);
            break;
        case StmtKind::While:
            genWhile(stmt);
            break;
        case StmtKind::DoWhile:
            genDoLoop(stmt, true);
            break;
        case StmtKind::RepeatUntil:
            genDoLoop(stmt, false);
            break;
        case StmtKind::For:
            genFor(stmt);
            break;
        case StmtKind::Switch:
            genSwitch(stmt);
            break;
        case StmtKind::Break:
            if (!jumps_.empty()) {
                emitJump(jumps_.back().breakLabel);
            }
            break;
        case StmtKind::Continue:
            for (auto it = jumps_.rbegin(); it != jumps_.rend(); ++it) {
                if (!it->isSwitch) {
                    emitJump(it->continueLabel);
                    break;
                }
            }
            break;
        case StmtKind::Return:
            if (stmt.expr) {
                const Operand value = genExpr(stmt.expr);
                span_ = stmt.span;
                emit(Opcode::RET, value);
            } else {
                emit(Opcode::RET);
            }
            break;
        case StmtKind::Block:
            genStmts(stmt.body);
            break;
        case StmtKind::ClassDef:
        case StmtKind::FuncDef:
        case StmtKind::Empty:
        case StmtKind::Error:
            break;
        }
    }

    void genObjectDeclaration(Stmt& stmt)
    {
        const Operand object = symbolOperand(stmt.objectSymbol);
        emit(Opcode::OBJ_NEW, classOperand(stmt.classSymbol), Operand::none(), object);
        if (stmt.ctorSymbol < 0) {
            return;
        }

        std::vector<Operand> values = genArguments(stmt.args);
        span_ = stmt.span;
        int slotNumber = 0;
        emit(Opcode::ARG, object, slot(slotNumber++));
        for (const auto& value : values) {
            emit(Opcode::ARG, value, slot(slotNumber++));
        }
        emit(Opcode::CALL_CTOR, callableOperand(stmt.ctorSymbol), count(slotNumber));
    }

    void genAssign(Stmt& stmt)
    {
        const Reference& ref = stmt.ref;
        const bool compound = stmt.assignOp != AssignOp::Assign;
        const bool isField = !(ref.kind == RefKind::Name && !ref.implicitMember);

        if (!isField) {
            const Operand target = symbolOperand(ref.symbol);
            if (!compound) {
                const Operand value = genExpr(stmt.expr);
                emit(Opcode::ASSIGN, value, Operand::none(), target);
                return;
            }
            // Read the current value first; keep it if the right side can change it.
            Operand current = target;
            if (mayMutate(stmt.expr)) {
                current = copyToTemp(target);
            }
            const Operand value = genExpr(stmt.expr);
            const Operand result = newTemp();
            emit(compoundOpcode(stmt.assignOp), current, value, result);
            emit(Opcode::ASSIGN, result, Operand::none(), target);
            return;
        }

        const Operand receiver = receiverOf(ref);
        const Operand field = memberOperand(ref.memberSymbol);
        if (!compound) {
            const Operand value = genExpr(stmt.expr);
            emit(Opcode::STORE_FIELD, receiver, field, value);
            return;
        }
        const Operand current = newTemp();
        emit(Opcode::LOAD_FIELD, receiver, field, current);
        const Operand value = genExpr(stmt.expr);
        const Operand result = newTemp();
        emit(compoundOpcode(stmt.assignOp), current, value, result);
        emit(Opcode::STORE_FIELD, receiver, field, result);
    }

    Operand genUpdate(const Expr& expr, bool valueNeeded)
    {
        const Reference& ref = expr.ref;
        const Opcode op = expr.increment ? Opcode::ADD : Opcode::SUB;
        const Operand one = ref.type.base == BaseType::Float
                                ? Operand::make(OperandKind::Float, "1.0")
                                : Operand::make(OperandKind::Int, "1");

        if (ref.kind == RefKind::Name && !ref.implicitMember) {
            const Operand target = symbolOperand(ref.symbol);
            // A postfix expression needs a snapshot before the write. A
            // standalone update discards its result, so a snapshot is unnecessary.
            const Operand old = valueNeeded && !expr.prefix ? copyToTemp(target) : target;
            const Operand result = newTemp();
            emit(op, old, one, result);
            emit(Opcode::ASSIGN, result, Operand::none(), target);
            return expr.prefix ? result : old;
        }

        const Operand receiver = receiverOf(ref);
        const Operand field = memberOperand(ref.memberSymbol);
        const Operand current = newTemp();
        emit(Opcode::LOAD_FIELD, receiver, field, current);
        const Operand result = newTemp();
        emit(op, current, one, result);
        emit(Opcode::STORE_FIELD, receiver, field, result);
        return expr.prefix ? result : current;
    }

    void genIf(Stmt& stmt)
    {
        const Operand condition = genExpr(stmt.expr);
        const Operand endLabel = newLabel();
        if (!stmt.elseStmt) {
            emit(Opcode::JMP_IF_FALSE, condition, Operand::none(), endLabel);
            genStmt(stmt.thenStmt);
            emitLabel(endLabel);
            return;
        }
        const Operand elseLabel = newLabel();
        emit(Opcode::JMP_IF_FALSE, condition, Operand::none(), elseLabel);
        genStmt(stmt.thenStmt);
        emitJump(endLabel);
        emitLabel(elseLabel);
        genStmt(stmt.elseStmt);
        emitLabel(endLabel);
    }

    void genWhile(Stmt& stmt)
    {
        const Operand conditionLabel = newLabel();
        const Operand endLabel = newLabel();
        emitLabel(conditionLabel);
        const Operand condition = genExpr(stmt.expr);
        emit(Opcode::JMP_IF_FALSE, condition, Operand::none(), endLabel);

        jumps_.push_back({endLabel, conditionLabel, false});
        genStmt(stmt.thenStmt);
        jumps_.pop_back();

        emitJump(conditionLabel);
        emitLabel(endLabel);
    }

    // do-while repeats while the condition is true, repeat-until while it is false.
    void genDoLoop(Stmt& stmt, bool repeatWhileTrue)
    {
        const Operand bodyLabel = newLabel();
        const Operand conditionLabel = newLabel();
        const Operand endLabel = newLabel();
        emitLabel(bodyLabel);

        jumps_.push_back({endLabel, conditionLabel, false});
        genStmt(stmt.thenStmt);
        jumps_.pop_back();

        emitLabel(conditionLabel);
        const Operand condition = genExpr(stmt.expr);
        emit(repeatWhileTrue ? Opcode::JMP_IF_TRUE : Opcode::JMP_IF_FALSE, condition,
             Operand::none(), bodyLabel);
        emitLabel(endLabel);
    }

    void genFor(Stmt& stmt)
    {
        genStmt(stmt.init);
        span_ = stmt.span;

        const Operand conditionLabel = newLabel();
        const Operand updateLabel = newLabel();
        const Operand endLabel = newLabel();
        emitLabel(conditionLabel);
        if (stmt.expr) {
            const Operand condition = genExpr(stmt.expr);
            emit(Opcode::JMP_IF_FALSE, condition, Operand::none(), endLabel);
        }

        jumps_.push_back({endLabel, updateLabel, false});
        genStmt(stmt.thenStmt);
        jumps_.pop_back();

        emitLabel(updateLabel);
        genStmt(stmt.update);
        emitJump(conditionLabel);
        emitLabel(endLabel);
    }

    void genSwitch(Stmt& stmt)
    {
        Operand selector = genExpr(stmt.expr);
        if (selector.kind != OperandKind::Temp) {
            selector = copyToTemp(selector);
        }

        const Operand endLabel = newLabel();
        std::vector<Operand> labels;
        Operand defaultLabel;
        for (const auto& section : stmt.cases) {
            labels.push_back(newLabel());
            if (section.isDefault) {
                defaultLabel = labels.back();
            }
        }

        for (std::size_t i = 0; i < stmt.cases.size(); ++i) {
            if (stmt.cases[i].isDefault) {
                continue;
            }
            const Operand matched = newTemp();
            emit(Opcode::EQ, selector,
                 Operand::make(OperandKind::Int, std::to_string(stmt.cases[i].value)), matched);
            emit(Opcode::JMP_IF_TRUE, matched, Operand::none(), labels[i]);
        }
        emitJump(defaultLabel.isNone() ? endLabel : defaultLabel);

        jumps_.push_back({endLabel, Operand::none(), true});
        for (std::size_t i = 0; i < stmt.cases.size(); ++i) {
            emitLabel(labels[i]);
            genStmts(stmt.cases[i].body);
        }
        jumps_.pop_back();
        emitLabel(endLabel);
    }
};

} // namespace

ProgramIR generateIr(Program& program, const SymbolTable& table,
                     DiagnosticCollector& diagnostics)
{
    Generator generator(program, table, diagnostics);
    return generator.run();
}

} // namespace compiler
