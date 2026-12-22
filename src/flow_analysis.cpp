/*
 * CoreLang flow analysis: definite initialization, return coverage, unused
 * variables. See flow_analysis.hpp for the contract.
 *
 * The analysis walks structured control flow. A FlowState is "unreachable" or
 * the set of tracked symbols definitely initialized on every path reaching the
 * current point. Only variables declared without an initializer are tracked;
 * parameters, constants, objects and attributes are always initialized.
 * Conditions that are the literals true/false make the other branch
 * unreachable; every other condition may go either way.
 *
 * Globals read inside a callable are not errors there: they become part of the
 * callable's summary ("needs"), and the check happens at each call site.
 */
#include "flow_analysis.hpp"

#include <algorithm>
#include <iterator>
#include <map>
#include <set>
#include <vector>

namespace compiler {

namespace {

struct FlowState {
    bool reachable = true;
    std::set<int> init;
};

FlowState unreachableState()
{
    FlowState state;
    state.reachable = false;
    return state;
}

FlowState joinStates(const FlowState& a, const FlowState& b)
{
    if (!a.reachable) {
        return b;
    }
    if (!b.reachable) {
        return a;
    }
    FlowState result;
    std::set_intersection(a.init.begin(), a.init.end(), b.init.begin(), b.init.end(),
                          std::inserter(result.init, result.init.begin()));
    return result;
}

struct Summary {
    std::set<int> needs;  // globals that must be initialized before the call
    bool writesAll = true;   // never returns normally (optimistic start value)
    std::set<int> writes;    // globals initialized on every normal exit

    bool operator==(const Summary& other) const
    {
        return needs == other.needs && writesAll == other.writesAll &&
               writes == other.writes;
    }
};

struct JumpContext {
    bool isSwitch = false;
    FlowState breakState = unreachableState();
    FlowState continueState = unreachableState();
};

class FlowAnalyzer {
public:
    FlowAnalyzer(Program& program, SymbolTable& table, DiagnosticCollector& diagnostics)
        : program_(program), table_(table), diag_(diagnostics)
    {
    }

    void run()
    {
        for (auto& item : program_.items) {
            collectCallables(item);
        }
        for (const auto& symbol : table_.symbols()) {
            if (isTracked(symbol) && symbol.scope == 0) {
                trackedGlobals_.insert(symbol.id);
            }
        }

        computeSummaries();

        emit_ = true;
        for (const auto& entry : callables_) {
            analyzeCallable(*entry.second);
        }
        for (auto* fn : unnamedCallables_) {
            analyzeCallable(*fn);
        }
        analyzeTopLevel();
        reportUnused();
        flush();
    }

private:
    Program& program_;
    SymbolTable& table_;
    DiagnosticCollector& diag_;

    std::map<int, Stmt*> callables_;      // by callable symbol id
    std::vector<Stmt*> unnamedCallables_;  // callables whose declaration failed
    std::map<int, Summary> summaries_;
    std::set<int> trackedGlobals_;

    bool emit_ = false;
    bool inCallable_ = false;
    Summary* current_ = nullptr;
    FlowState state_;
    FlowState exitState_;
    std::vector<JumpContext> jumps_;
    std::vector<Diagnostic> pending_;

    // ---- setup -------------------------------------------------------------

    static bool isTracked(const Symbol& symbol)
    {
        return symbol.kind == SymbolKind::Variable && !symbol.hasInitializer;
    }

    void collectCallables(const StmtPtr& stmt)
    {
        if (!stmt) {
            return;
        }
        switch (stmt->kind) {
        case StmtKind::FuncDef:
            if (stmt->symbol >= 0) {
                callables_[stmt->symbol] = stmt.get();
            } else {
                unnamedCallables_.push_back(stmt.get());
            }
            for (const auto& child : stmt->body) {
                collectCallables(child);
            }
            break;
        case StmtKind::ClassDef:
            for (const auto& member : stmt->members) {
                if (!member.isField) {
                    collectCallables(member.method);
                }
            }
            break;
        case StmtKind::Block:
            for (const auto& child : stmt->body) {
                collectCallables(child);
            }
            break;
        case StmtKind::If:
            collectCallables(stmt->thenStmt);
            collectCallables(stmt->elseStmt);
            break;
        case StmtKind::While:
        case StmtKind::DoWhile:
        case StmtKind::RepeatUntil:
        case StmtKind::For:
            collectCallables(stmt->thenStmt);
            break;
        case StmtKind::Switch:
            for (const auto& section : stmt->cases) {
                for (const auto& child : section.body) {
                    collectCallables(child);
                }
            }
            break;
        default:
            break;
        }
    }

    void computeSummaries()
    {
        for (const auto& entry : callables_) {
            summaries_[entry.first] = Summary();
        }
        const std::size_t limit = callables_.size() * 4 + 8;
        for (std::size_t round = 0; round < limit; ++round) {
            bool changed = false;
            for (const auto& entry : callables_) {
                const Summary updated = analyzeCallable(*entry.second);
                if (!(updated == summaries_[entry.first])) {
                    summaries_[entry.first] = updated;
                    changed = true;
                }
            }
            if (!changed) {
                break;
            }
        }
    }

    // ---- reporting ---------------------------------------------------------

    void report(Severity severity, const std::string& code, const std::string& message,
                const Span& span)
    {
        if (!emit_) {
            return;
        }
        Diagnostic diagnostic;
        diagnostic.phase = Phase::Flow;
        diagnostic.severity = severity;
        diagnostic.code = code;
        diagnostic.message = message;
        diagnostic.span = span;
        pending_.push_back(diagnostic);
    }

    void flush()
    {
        std::stable_sort(pending_.begin(), pending_.end(),
                         [](const Diagnostic& a, const Diagnostic& b) {
                             if (a.span.begin.line != b.span.begin.line) {
                                 return a.span.begin.line < b.span.begin.line;
                             }
                             return a.span.begin.column < b.span.begin.column;
                         });
        for (const auto& diagnostic : pending_) {
            diag_.add(diagnostic.phase, diagnostic.severity, diagnostic.code,
                      diagnostic.message, diagnostic.span);
        }
        pending_.clear();
    }

    void reportUnused()
    {
        for (const auto& symbol : table_.symbols()) {
            if (symbol.used) {
                continue;
            }
            if (symbol.kind == SymbolKind::Parameter) {
                report(Severity::Warning, "unused-parameter",
                       "parameter '" + symbol.name + "' is never used", symbol.span);
            } else if (symbol.kind == SymbolKind::Variable ||
                       symbol.kind == SymbolKind::Object) {
                report(Severity::Warning, "unused-variable",
                       "variable '" + symbol.name + "' is declared but never used",
                       symbol.span);
            }
        }
    }

    // ---- callables and top level -------------------------------------------

    Summary analyzeCallable(Stmt& fn)
    {
        Summary summary;
        summary.needs.clear();

        const bool savedInCallable = inCallable_;
        Summary* savedCurrent = current_;
        FlowState savedState = state_;
        FlowState savedExit = exitState_;
        auto savedJumps = jumps_;

        inCallable_ = true;
        current_ = &summary;
        state_ = FlowState();
        for (const auto& param : fn.params) {
            if (param.symbol >= 0) {
                state_.init.insert(param.symbol);
            }
        }
        exitState_ = unreachableState();
        jumps_.clear();

        flowStmts(fn.body);
        exitState_ = joinStates(exitState_, state_);

        if (state_.reachable && !fn.isConstructor && fn.returnType != BaseType::Void) {
            report(Severity::Error, "missing-return",
                   "function '" + fn.funcName + "' can reach its end without returning a "
                   "value of type " + std::string(baseTypeName(fn.returnType)),
                   fn.nameSpanFunc);
        }

        summary.writesAll = !exitState_.reachable;
        if (exitState_.reachable) {
            for (int id : exitState_.init) {
                if (trackedGlobals_.count(id) != 0) {
                    summary.writes.insert(id);
                }
            }
        }

        inCallable_ = savedInCallable;
        current_ = savedCurrent;
        state_ = savedState;
        exitState_ = savedExit;
        jumps_ = savedJumps;
        return summary;
    }

    void analyzeTopLevel()
    {
        inCallable_ = false;
        current_ = nullptr;
        state_ = FlowState();
        jumps_.clear();
        for (auto& item : program_.items) {
            flowStmt(item);
        }
    }

    // ---- reads and writes --------------------------------------------------

    void markUsed(int id)
    {
        if (table_.valid(id)) {
            table_.at(id).used = true;
        }
    }

    void readSymbol(int id, const Span& span)
    {
        if (!state_.reachable || !table_.valid(id)) {
            return;
        }
        markUsed(id);
        const Symbol& symbol = table_.at(id);
        if (!isTracked(symbol) || state_.init.count(id) != 0) {
            return;
        }
        if (inCallable_ && symbol.scope == 0) {
            current_->needs.insert(id);
            return;
        }
        report(Severity::Error, "uninitialized-variable",
               "variable '" + symbol.name + "' is used before it is initialized", span);
    }

    void writeSymbol(int id)
    {
        if (state_.reachable && table_.valid(id)) {
            state_.init.insert(id);
        }
    }

    static int calleeOf(const Reference& ref)
    {
        if (ref.kind == RefKind::Name && !ref.implicitMember) {
            return ref.symbol;
        }
        return ref.memberSymbol;
    }

    void applyCall(int callee, const Span& span)
    {
        if (!state_.reachable || callee < 0) {
            return;
        }
        auto found = summaries_.find(callee);
        if (found == summaries_.end()) {
            return;
        }
        const Summary& summary = found->second;
        for (int id : summary.needs) {
            if (state_.init.count(id) != 0) {
                continue;
            }
            if (inCallable_) {
                current_->needs.insert(id);
            } else {
                report(Severity::Error, "uninitialized-variable",
                       "variable '" + table_.at(id).name + "' is used before it is "
                       "initialized (read by '" + table_.qualifiedName(callee) + "')",
                       span);
            }
        }
        if (summary.writesAll) {
            state_.init.insert(trackedGlobals_.begin(), trackedGlobals_.end());
        } else {
            state_.init.insert(summary.writes.begin(), summary.writes.end());
        }
    }

    // ---- expressions -------------------------------------------------------

    void flowRef(const Reference& ref)
    {
        switch (ref.kind) {
        case RefKind::Name:
            if (!ref.implicitMember && ref.symbol >= 0) {
                readSymbol(ref.symbol, ref.span);
            }
            break;
        case RefKind::Member:
            if (state_.reachable && ref.symbol >= 0) {
                markUsed(ref.symbol);
            }
            break;
        case RefKind::ThisMember:
            break;
        }
    }

    void flowExpr(const ExprPtr& expr)
    {
        if (!expr) {
            return;
        }
        switch (expr->kind) {
        case ExprKind::Ref:
            flowRef(expr->ref);
            break;
        case ExprKind::Update:
            if (!expr->type.isError()) {
                flowTarget(expr->ref, true);
            }
            break;
        case ExprKind::Call:
            for (const auto& arg : expr->args) {
                flowExpr(arg);
            }
            if (expr->ref.kind == RefKind::Member && state_.reachable && expr->ref.symbol >= 0) {
                markUsed(expr->ref.symbol);
            }
            applyCall(calleeOf(expr->ref), expr->span);
            break;
        case ExprKind::Unary:
            flowExpr(expr->lhs);
            break;
        case ExprKind::Binary:
            if (expr->binaryOp == BinaryOp::And || expr->binaryOp == BinaryOp::Or) {
                flowExpr(expr->lhs);
                const int left = literalCondition(expr->lhs);
                const int skipValue = expr->binaryOp == BinaryOp::And ? 0 : 1;
                if (left == skipValue) {
                    break;
                }
                const FlowState afterLeft = state_;
                flowExpr(expr->rhs);
                // Only an unknown left operand permits both paths.
                if (left < 0) {
                    state_ = joinStates(afterLeft, state_);
                }
            } else {
                flowExpr(expr->lhs);
                flowExpr(expr->rhs);
            }
            break;
        default:
            break;
        }
    }

    // 1 = literal true, 0 = literal false, -1 = unknown. A missing condition is true.
    static int literalCondition(const ExprPtr& expr)
    {
        if (!expr) {
            return 1;
        }
        if (expr->kind == ExprKind::BoolLit) {
            return expr->text == "true" ? 1 : 0;
        }
        return -1;
    }

    // ---- statements --------------------------------------------------------

    void flowStmts(const std::vector<StmtPtr>& statements)
    {
        for (const auto& stmt : statements) {
            flowStmt(stmt);
        }
    }

    void flowTarget(const Reference& ref, bool alsoRead)
    {
        switch (ref.kind) {
        case RefKind::Name:
            if (!ref.implicitMember && ref.symbol >= 0) {
                if (alsoRead) {
                    readSymbol(ref.symbol, ref.span);
                }
                writeSymbol(ref.symbol);
            }
            break;
        case RefKind::Member:
            if (state_.reachable && ref.symbol >= 0) {
                markUsed(ref.symbol);
            }
            break;
        case RefKind::ThisMember:
            break;
        }
    }

    void flowStmt(const StmtPtr& stmtPtr)
    {
        if (!stmtPtr) {
            return;
        }
        const Stmt& stmt = *stmtPtr;

        switch (stmt.kind) {
        case StmtKind::VarDecl:
        case StmtKind::ConstDecl:
            for (const auto& declarator : stmt.declarators) {
                if (declarator.init) {
                    flowExpr(declarator.init);
                    writeSymbol(declarator.symbol);
                }
            }
            break;
        case StmtKind::ObjectDecl:
            for (const auto& arg : stmt.args) {
                flowExpr(arg);
            }
            applyCall(stmt.ctorSymbol, stmt.span);
            break;
        case StmtKind::Assign:
            // Compound assignments capture their old target before evaluating
            // an RHS that may modify it, matching the IR generation order.
            if (stmt.assignOp != AssignOp::Assign) {
                flowRef(stmt.ref);
            }
            flowExpr(stmt.expr);
            flowTarget(stmt.ref, false);
            break;
        case StmtKind::Update:
            flowExpr(stmt.expr);
            break;
        case StmtKind::CallStmt:
            flowExpr(stmt.expr);
            break;
        case StmtKind::If:
            flowIf(stmt);
            break;
        case StmtKind::While:
            flowWhile(stmt);
            break;
        case StmtKind::DoWhile:
            flowDoLoop(stmt, false);
            break;
        case StmtKind::RepeatUntil:
            flowDoLoop(stmt, true);
            break;
        case StmtKind::For:
            flowFor(stmt);
            break;
        case StmtKind::Switch:
            flowSwitch(stmt);
            break;
        case StmtKind::Break:
            // A misplaced break (already an error) has no target to jump to.
            if (!jumps_.empty()) {
                jumps_.back().breakState = joinStates(jumps_.back().breakState, state_);
                state_ = unreachableState();
            }
            break;
        case StmtKind::Continue:
            for (auto it = jumps_.rbegin(); it != jumps_.rend(); ++it) {
                if (!it->isSwitch) {
                    it->continueState = joinStates(it->continueState, state_);
                    state_ = unreachableState();
                    break;
                }
            }
            break;
        case StmtKind::Return:
            flowExpr(stmt.expr);
            if (inCallable_) {
                exitState_ = joinStates(exitState_, state_);
                state_ = unreachableState();
            }
            break;
        case StmtKind::Block:
            flowStmts(stmt.body);
            break;
        case StmtKind::ClassDef:
        case StmtKind::FuncDef:
        case StmtKind::Empty:
        case StmtKind::Error:
            break;
        }
    }

    void flowIf(const Stmt& stmt)
    {
        flowExpr(stmt.expr);
        const FlowState afterCondition = state_;
        const int literal = literalCondition(stmt.expr);

        state_ = literal == 0 ? unreachableState() : afterCondition;
        flowStmt(stmt.thenStmt);
        const FlowState thenOut = state_;

        state_ = literal == 1 ? unreachableState() : afterCondition;
        flowStmt(stmt.elseStmt);
        state_ = joinStates(thenOut, state_);
    }

    void flowWhile(const Stmt& stmt)
    {
        flowExpr(stmt.expr);
        const FlowState head = state_;
        const int literal = literalCondition(stmt.expr);

        jumps_.push_back(JumpContext());
        state_ = literal == 0 ? unreachableState() : head;
        flowStmt(stmt.thenStmt);
        const JumpContext context = jumps_.back();
        jumps_.pop_back();

        state_ = joinStates(literal == 1 ? unreachableState() : head, context.breakState);
    }

    // do-while exits when the condition is false; repeat-until when it is true.
    void flowDoLoop(const Stmt& stmt, bool exitsOnTrue)
    {
        jumps_.push_back(JumpContext());
        flowStmt(stmt.thenStmt);
        const JumpContext context = jumps_.back();
        jumps_.pop_back();

        state_ = joinStates(state_, context.continueState);
        flowExpr(stmt.expr);

        const int literal = literalCondition(stmt.expr);
        const int staysInLoop = exitsOnTrue ? 0 : 1;
        const FlowState exitState = literal == staysInLoop ? unreachableState() : state_;
        state_ = joinStates(exitState, context.breakState);
    }

    void flowFor(const Stmt& stmt)
    {
        flowStmt(stmt.init);
        flowExpr(stmt.expr);
        const FlowState head = state_;
        const int literal = literalCondition(stmt.expr);

        jumps_.push_back(JumpContext());
        state_ = literal == 0 ? unreachableState() : head;
        flowStmt(stmt.thenStmt);
        const JumpContext context = jumps_.back();
        jumps_.pop_back();

        state_ = joinStates(state_, context.continueState);
        flowStmt(stmt.update);

        state_ = joinStates(literal == 1 ? unreachableState() : head, context.breakState);
    }

    void flowSwitch(const Stmt& stmt)
    {
        flowExpr(stmt.expr);
        const FlowState entry = state_;

        JumpContext context;
        context.isSwitch = true;
        jumps_.push_back(context);

        bool hasDefault = false;
        FlowState fallThrough = unreachableState();
        for (const auto& section : stmt.cases) {
            state_ = joinStates(entry, fallThrough);
            flowStmts(section.body);
            fallThrough = state_;
            hasDefault = hasDefault || section.isDefault;
        }

        const JumpContext finished = jumps_.back();
        jumps_.pop_back();

        FlowState exitState = joinStates(fallThrough, finished.breakState);
        if (!hasDefault) {
            exitState = joinStates(exitState, entry);
        }
        state_ = exitState;
    }
};

} // namespace

void analyzeFlow(Program& program, SymbolTable& table, DiagnosticCollector& diagnostics)
{
    FlowAnalyzer analyzer(program, table, diagnostics);
    analyzer.run();
}

} // namespace compiler
