#ifndef CORELANG_SYMBOL_TABLE_HPP
#define CORELANG_SYMBOL_TABLE_HPP

#include <cstddef>
#include <deque>
#include <map>
#include <optional>
#include <string>

namespace compiler {

enum class PrimitiveType { Int, Float, Bool, String };
enum class SymbolKind { Variable, Constant, Parameter };

struct VariableSymbol {
    PrimitiveType type;
    int declarationLine;
    bool initialized = false;
    bool used = false;
    SymbolKind kind = SymbolKind::Variable;
};

class SymbolTable {
public:
    void enterScope()
    {
        const auto parent = currentScope_;
        scopes_.push_back(Scope{parent, {}});
        currentScope_ = scopes_.size() - 1;
    }

    void leaveScope()
    {
        currentScope_ = scopes_[currentScope_].parent.value_or(0);
    }

    bool declareVariable(const std::string& name, VariableSymbol symbol)
    {
        return scopes_[currentScope_].variables.try_emplace(name, symbol).second;
    }

    VariableSymbol* lookupVariable(const std::string& name)
    {
        for (auto scopeId = std::optional<std::size_t>{currentScope_};
             scopeId.has_value();
             scopeId = scopes_[*scopeId].parent) {
            auto& variables = scopes_[*scopeId].variables;
            const auto entry = variables.find(name);
            if (entry != variables.end()) {
                return &entry->second;
            }
        }

        return nullptr;
    }

private:
    struct Scope {
        std::optional<std::size_t> parent;
        std::map<std::string, VariableSymbol> variables;
    };

    std::deque<Scope> scopes_{Scope{}};
    std::size_t currentScope_ = 0;
};

} // namespace compiler

#endif
