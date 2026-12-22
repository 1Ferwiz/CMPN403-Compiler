/*
 * Scoped symbol table.
 *
 * Every scope and symbol keeps a stable integer id for the whole compilation:
 * scopes are never discarded when they close, so the report can list them and
 * later passes can refer to them. Symbol ids start at 1 and scope ids at 0
 * (the global scope). Later passes key their facts by symbol id, not spelling.
 *
 * A symbol records its kind, type or callable signature, declaring scope,
 * owning class (for members and parameters) and declaration span. Class
 * members live in their class scope; a method's scope is a child of its class
 * scope so unqualified member names resolve after locals and parameters.
 */
#ifndef CORELANG_SYMBOL_TABLE_HPP
#define CORELANG_SYMBOL_TABLE_HPP

#include <map>
#include <string>
#include <vector>

#include "ast.hpp"

namespace compiler {

enum class SymbolKind {
    Variable, Constant, Parameter, Function, Class, Field, Method, Constructor, Object
};

inline const char* symbolKindName(SymbolKind kind)
{
    switch (kind) {
    case SymbolKind::Variable: return "variable";
    case SymbolKind::Constant: return "constant";
    case SymbolKind::Parameter: return "parameter";
    case SymbolKind::Function: return "function";
    case SymbolKind::Class: return "class";
    case SymbolKind::Field: return "attribute";
    case SymbolKind::Method: return "method";
    case SymbolKind::Constructor: return "constructor";
    case SymbolKind::Object: return "object";
    }
    return "variable";
}

struct Symbol {
    int id = -1;
    SymbolKind kind = SymbolKind::Variable;
    std::string name;
    int scope = 0;       // scope the symbol is declared in
    int owner = -1;      // class symbol (members) or callable symbol (parameters)
    Span span;           // declaration position
    Type type;           // value type, or return type for callables
    std::vector<Type> paramTypes;      // callables
    std::vector<int> paramSymbols;     // callables, aligned with paramTypes
    // Closed default expressions, validated once and read-only at call sites.
    std::vector<ExprPtr> paramDefaults; // null for required parameters
    std::size_t requiredParams = 0;
    bool validDefaults = true;
    bool hasInitializer = false;       // declared with a value
    bool used = false;                 // set by flow analysis
    std::string defaultText;           // attributes: default or literal initializer
    int ordinal = 0;                   // per-name counter for variable-like symbols
};

struct Scope {
    int id = 0;
    int parent = -1;
    std::string kind;   // global, block, function, method, constructor, class, for, switch
    std::string label;  // callable or class name where relevant
    std::vector<int> symbols;            // declaration order
    std::map<std::string, int> names;    // visible by name
};

struct ClassInfo {
    int symbol = -1;
    int scope = -1;
    std::vector<int> fields;     // declaration order
    std::vector<int> methods;    // declaration order
    int constructor = -1;
    std::map<std::string, int> members;  // fields and methods by name
};

class SymbolTable {
public:
    SymbolTable()
    {
        Scope global;
        global.id = 0;
        global.parent = -1;
        global.kind = "global";
        scopes_.push_back(global);
    }

    int currentScope() const { return current_; }
    void setCurrentScope(int scope) { current_ = scope; }

    int openScope(const std::string& kind, const std::string& label = "")
    {
        Scope scope;
        scope.id = static_cast<int>(scopes_.size());
        scope.parent = current_;
        scope.kind = kind;
        scope.label = label;
        scopes_.push_back(scope);
        current_ = scope.id;
        return scope.id;
    }

    void closeScope()
    {
        if (scopes_[current_].parent >= 0) {
            current_ = scopes_[current_].parent;
        }
    }

    // Declares a symbol in the current scope. Returns its id, or -1 when the
    // name is already declared there (the existing id goes to *existing).
    // Unnamed bindings (constructors) are recorded but do not take the name.
    int declare(Symbol symbol, int* existing = nullptr, bool bindName = true)
    {
        Scope& scope = scopes_[current_];
        if (bindName) {
            auto found = scope.names.find(symbol.name);
            if (found != scope.names.end()) {
                if (existing != nullptr) {
                    *existing = found->second;
                }
                return -1;
            }
        }

        symbol.id = static_cast<int>(symbols_.size()) + 1;
        symbol.scope = current_;
        if (symbol.kind == SymbolKind::Variable || symbol.kind == SymbolKind::Constant ||
            symbol.kind == SymbolKind::Parameter || symbol.kind == SymbolKind::Object) {
            symbol.ordinal = ++ordinals_[symbol.name];
        }
        if (bindName) {
            scope.names[symbol.name] = symbol.id;
        }
        scope.symbols.push_back(symbol.id);
        symbols_.push_back(symbol);
        return symbol.id;
    }

    // Visible binding of a name from the current scope outward, or -1.
    int lookup(const std::string& name) const
    {
        for (int scope = current_; scope >= 0; scope = scopes_[scope].parent) {
            auto found = scopes_[scope].names.find(name);
            if (found != scopes_[scope].names.end()) {
                return found->second;
            }
        }
        return -1;
    }

    int lookupInScope(int scope, const std::string& name) const
    {
        auto found = scopes_[scope].names.find(name);
        return found == scopes_[scope].names.end() ? -1 : found->second;
    }

    // True when `scope` is `ancestor` or nested inside it.
    bool isInside(int scope, int ancestor) const
    {
        for (; scope >= 0; scope = scopes_[scope].parent) {
            if (scope == ancestor) {
                return true;
            }
        }
        return false;
    }

    Symbol& at(int id) { return symbols_[static_cast<std::size_t>(id - 1)]; }
    const Symbol& at(int id) const { return symbols_[static_cast<std::size_t>(id - 1)]; }
    bool valid(int id) const { return id >= 1 && id <= static_cast<int>(symbols_.size()); }

    Scope& scope(int id) { return scopes_[static_cast<std::size_t>(id)]; }
    const Scope& scope(int id) const { return scopes_[static_cast<std::size_t>(id)]; }

    const std::vector<Symbol>& symbols() const { return symbols_; }
    const std::vector<Scope>& scopes() const { return scopes_; }

    ClassInfo& createClass(int classSymbol, int classScope)
    {
        ClassInfo& info = classes_[classSymbol];
        info.symbol = classSymbol;
        info.scope = classScope;
        return info;
    }
    bool isClass(int symbol) const { return classes_.count(symbol) != 0; }
    ClassInfo& classInfo(int symbol) { return classes_.at(symbol); }
    const ClassInfo& classInfo(int symbol) const { return classes_.at(symbol); }
    const std::map<int, ClassInfo>& classes() const { return classes_; }

    std::string typeName(const Type& type) const
    {
        if (type.base == BaseType::Object && valid(type.classId)) {
            return at(type.classId).name;
        }
        return baseTypeName(type.base);
    }

    // int(int, float = 2) for callables, with an expression marker for
    // non-literal defaults. The full AST is retained in paramDefaults.
    std::string signature(int id) const
    {
        const Symbol& symbol = at(id);
        std::string text = typeName(symbol.type) + "(";
        for (std::size_t i = 0; i < symbol.paramTypes.size(); ++i) {
            if (i != 0) {
                text += ", ";
            }
            text += typeName(symbol.paramTypes[i]);
            if (i < symbol.paramDefaults.size() && symbol.paramDefaults[i]) {
                const Expr& value = *symbol.paramDefaults[i];
                text += " = " + (value.text.empty() ? "<expression>" : value.text);
            }
        }
        return text + ")";
    }

    // Name used in diagnostics: Class.member for members, plain otherwise.
    std::string qualifiedName(int id) const
    {
        const Symbol& symbol = at(id);
        if ((symbol.kind == SymbolKind::Field || symbol.kind == SymbolKind::Method ||
             symbol.kind == SymbolKind::Constructor) && valid(symbol.owner)) {
            return at(symbol.owner).name + "." + symbol.name;
        }
        return symbol.name;
    }

    // Unique spelling used by reports and quadruples: x#1 for variable-like
    // symbols, Class.member for members, the plain name for the rest.
    std::string displayName(int id) const
    {
        const Symbol& symbol = at(id);
        if (symbol.ordinal > 0) {
            return symbol.name + "#" + std::to_string(symbol.ordinal);
        }
        return qualifiedName(id);
    }

private:
    std::vector<Scope> scopes_;
    std::vector<Symbol> symbols_;
    std::map<int, ClassInfo> classes_;
    std::map<std::string, int> ordinals_;
    int current_ = 0;
};

} // namespace compiler

#endif
