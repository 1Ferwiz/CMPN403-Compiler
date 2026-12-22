/*
 * Text and JSON rendering of a compilation result. See report.hpp.
 */
#include "report.hpp"

#include <algorithm>
#include <cstdio>
#include <sstream>
#include <vector>

namespace compiler {

namespace {

std::string plural(std::size_t count, const std::string& word)
{
    return std::to_string(count) + " " + word + (count == 1 ? "" : "s");
}

std::string typeText(const SymbolTable& table, const Symbol& symbol)
{
    switch (symbol.kind) {
    case SymbolKind::Function:
    case SymbolKind::Method:
    case SymbolKind::Constructor:
        return table.signature(symbol.id);
    case SymbolKind::Class:
        return "class";
    default:
        return table.typeName(symbol.type);
    }
}

std::string ownerText(const SymbolTable& table, const Symbol& symbol)
{
    return table.valid(symbol.owner) ? table.qualifiedName(symbol.owner) : "-";
}

std::string detailsText(const Symbol& symbol, bool flowAnalyzed)
{
    std::vector<std::string> parts;
    switch (symbol.kind) {
    case SymbolKind::Constant:
        parts.push_back("const");
        break;
    case SymbolKind::Variable:
    case SymbolKind::Parameter:
    case SymbolKind::Object:
        parts.push_back(symbol.hasInitializer ? "initialized" : "uninitialized");
        if (flowAnalyzed) {
            parts.push_back(symbol.used ? "used" : "unused");
        }
        break;
    case SymbolKind::Field:
        parts.push_back("default=" + symbol.defaultText);
        break;
    default:
        break;
    }
    std::string text;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        text += (i == 0 ? "" : ", ") + parts[i];
    }
    return text.empty() ? "-" : text;
}

std::string scopeTitle(const SymbolTable& table, const Scope& scope)
{
    std::string title = "Scope " + std::to_string(scope.id) + " (" + scope.kind;
    if (!scope.label.empty()) {
        title += " " + scope.label;
    }
    if (scope.parent >= 0) {
        title += ", parent " + std::to_string(scope.parent);
    }
    (void)table;
    return title + ")";
}

void padded(std::ostringstream& out, const std::string& text, std::size_t width)
{
    out << text;
    for (std::size_t i = text.size(); i < width; ++i) {
        out << ' ';
    }
}

std::string renderSymbolTable(const SymbolTable& table, bool flowAnalyzed)
{
    struct Row {
        std::vector<std::string> cells;
    };
    const std::vector<std::string> headers = {"ID", "Name", "Kind", "Type", "Owner", "Line:Col",
                                              "Details"};

    std::ostringstream out;
    for (const auto& scope : table.scopes()) {
        if (scope.symbols.empty()) {
            continue;
        }

        std::vector<Row> rows;
        for (int id : scope.symbols) {
            const Symbol& symbol = table.at(id);
            Row row;
            row.cells = {std::to_string(symbol.id), table.displayName(symbol.id),
                         symbolKindName(symbol.kind), typeText(table, symbol),
                         ownerText(table, symbol),
                         std::to_string(symbol.span.begin.line) + ":" +
                             std::to_string(symbol.span.begin.column),
                         detailsText(symbol, flowAnalyzed)};
            rows.push_back(row);
        }

        std::vector<std::size_t> widths;
        for (const auto& header : headers) {
            widths.push_back(header.size());
        }
        for (const auto& row : rows) {
            for (std::size_t i = 0; i < row.cells.size(); ++i) {
                widths[i] = std::max(widths[i], row.cells[i].size());
            }
        }

        out << scopeTitle(table, scope) << '\n';
        out << "  ";
        for (std::size_t i = 0; i < headers.size(); ++i) {
            padded(out, headers[i], widths[i] + 2);
        }
        out << '\n';
        for (const auto& row : rows) {
            out << "  ";
            for (std::size_t i = 0; i < row.cells.size(); ++i) {
                padded(out, row.cells[i], widths[i] + 2);
            }
            out << '\n';
        }
        out << '\n';
    }
    return out.str();
}

std::string jsonEscape(const std::string& text)
{
    std::string out;
    for (unsigned char c : text) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                char buffer[8];
                std::snprintf(buffer, sizeof buffer, "\\u%04x", c);
                out += buffer;
            } else {
                out += static_cast<char>(c);
            }
        }
    }
    return out;
}

std::string q(const std::string& text) { return "\"" + jsonEscape(text) + "\""; }

std::string spanJson(const Span& span)
{
    return "{\"begin\": {\"line\": " + std::to_string(span.begin.line) + ", \"column\": " +
           std::to_string(span.begin.column) + "}, \"end\": {\"line\": " +
           std::to_string(span.end.line) + ", \"column\": " + std::to_string(span.end.column) +
           "}}";
}

std::string operandJson(const Operand& operand)
{
    return q(operand.isNone() ? "_" : operand.text);
}

void quadJson(std::ostringstream& out, const std::string& region, const std::string& kind,
              const Quad& quad, bool& first)
{
    out << (first ? "\n    " : ",\n    ");
    first = false;
    out << "{\"region\": " << q(region) << ", \"regionKind\": " << q(kind)
        << ", \"op\": " << q(opcodeName(quad.op)) << ", \"arg1\": " << operandJson(quad.a)
        << ", \"arg2\": " << operandJson(quad.b) << ", \"result\": " << operandJson(quad.result)
        << ", \"line\": " << quad.span.begin.line << ", \"column\": " << quad.span.begin.column
        << "}";
}

} // namespace

std::string renderDiagnosticsText(const DiagnosticCollector& diagnostics)
{
    std::string text;
    for (const auto& diagnostic : diagnostics.all()) {
        text += DiagnosticCollector::format(diagnostic) + "\n";
    }
    return text;
}

std::string renderReportText(const ReportInput& input)
{
    const DiagnosticCollector& diagnostics = *input.diagnostics;
    const bool failed = diagnostics.hasErrors();
    std::ostringstream out;

    if (input.syntaxOnly) {
        if (!failed) {
            out << "Parsing successful.\n";
        }
        return out.str();
    }

    if (input.table != nullptr) {
        out << (failed ? "Symbol table (partial: errors were found):\n"
                       : "Symbol table:\n");
        out << renderSymbolTable(*input.table, input.flowAnalyzed);
        if (input.table->scopes().size() > 0 && input.table->symbols().empty()) {
            out << "(no declarations)\n\n";
        }
    } else {
        out << "Symbol table and quadruples unavailable after an internal failure.\n\n";
    }

    if (input.ir != nullptr) {
        out << "Quadruples:\n" << formatProgram(*input.ir) << "\n";
    } else if (input.table != nullptr) {
        out << "Quadruples not generated because errors were found.\n\n";
    }

    out << (failed ? "Compilation failed: " : "Compilation successful: ")
        << plural(diagnostics.errorCount(), "error") << ", "
        << plural(diagnostics.warningCount(), "warning") << ".\n";
    return out.str();
}

std::string renderReportJson(const ReportInput& input)
{
    const DiagnosticCollector& diagnostics = *input.diagnostics;
    const bool failed = diagnostics.hasErrors();
    std::ostringstream out;

    out << "{\n";
    out << "  \"schemaVersion\": 1,\n";
    out << "  \"status\": " << q(failed ? "failed" : "ok") << ",\n";
    out << "  \"mode\": " << q(input.syntaxOnly ? "syntax-only" : "compile") << ",\n";
    out << "  \"complete\": " << ((input.syntaxOnly ? !failed : input.ir != nullptr) ? "true" : "false")
        << ",\n";
    out << "  \"summary\": {\"errors\": " << diagnostics.errorCount()
        << ", \"warnings\": " << diagnostics.warningCount() << "},\n";

    out << "  \"diagnostics\": [";
    bool first = true;
    for (const auto& d : diagnostics.all()) {
        out << (first ? "\n    " : ",\n    ");
        first = false;
        out << "{\"phase\": " << q(phaseName(d.phase)) << ", \"severity\": "
            << q(severityName(d.severity)) << ", \"code\": " << q(d.code)
            << ", \"message\": " << q(d.message) << ", \"span\": " << spanJson(d.span) << "}";
    }
    out << (first ? "" : "\n  ") << "],\n";

    out << "  \"scopes\": [";
    first = true;
    if (input.table != nullptr) {
        for (const auto& scope : input.table->scopes()) {
            out << (first ? "\n    " : ",\n    ");
            first = false;
            out << "{\"id\": " << scope.id << ", \"parent\": " << scope.parent
                << ", \"kind\": " << q(scope.kind) << ", \"label\": " << q(scope.label)
                << ", \"symbols\": [";
            for (std::size_t i = 0; i < scope.symbols.size(); ++i) {
                out << (i == 0 ? "" : ", ") << scope.symbols[i];
            }
            out << "]}";
        }
    }
    out << (first ? "" : "\n  ") << "],\n";

    out << "  \"symbols\": [";
    first = true;
    if (input.table != nullptr) {
        const SymbolTable& table = *input.table;
        for (const auto& symbol : table.symbols()) {
            out << (first ? "\n    " : ",\n    ");
            first = false;
            out << "{\"id\": " << symbol.id << ", \"name\": " << q(symbol.name)
                << ", \"displayName\": " << q(table.displayName(symbol.id))
                << ", \"kind\": " << q(symbolKindName(symbol.kind))
                << ", \"type\": " << q(typeText(table, symbol)) << ", \"scope\": " << symbol.scope
                << ", \"owner\": " << (table.valid(symbol.owner) ? symbol.owner : -1)
                << ", \"line\": " << symbol.span.begin.line
                << ", \"column\": " << symbol.span.begin.column
                << ", \"initialized\": " << (symbol.hasInitializer ? "true" : "false")
                << ", \"used\": " << (input.flowAnalyzed ? (symbol.used ? "true" : "false") : "null");
            if (symbol.kind == SymbolKind::Field) {
                out << ", \"default\": " << q(symbol.defaultText);
            }
            out << "}";
        }
    }
    out << (first ? "" : "\n  ") << "],\n";

    out << "  \"quadruples\": [";
    first = true;
    if (input.ir != nullptr) {
        for (const auto& quad : input.ir->layout) {
            quadJson(out, "layout", "layout", quad, first);
        }
        for (const auto& region : input.ir->regions) {
            for (const auto& quad : region.quads) {
                quadJson(out, region.name, region.kind, quad, first);
            }
        }
    }
    out << (first ? "" : "\n  ") << "]\n";
    out << "}\n";
    return out.str();
}

} // namespace compiler
