/*
 * Compilation diagnostics and source locations.
 *
 * One-based source positions and half-open spans shared by every pass. A
 * DiagnosticCollector is owned by one compilation and keeps diagnostics in
 * the order they were reported. Text and JSON rendering live in report.cpp
 * so both interfaces describe the same data.
 */
#ifndef CORELANG_DIAGNOSTICS_HPP
#define CORELANG_DIAGNOSTICS_HPP

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace compiler {

struct Position {
    int line = 1;
    int column = 1;
};

// Half-open range: [begin, end).
struct Span {
    Position begin;
    Position end;
};

enum class Phase { Lexical, Syntax, Semantic, Flow, Internal };
enum class Severity { Error, Warning };

struct Diagnostic {
    Phase phase = Phase::Semantic;
    Severity severity = Severity::Error;
    std::string code;     // stable kebab-case identifier, e.g. "duplicate-declaration"
    std::string message;  // human readable text
    Span span;
};

inline const char* phaseName(Phase phase)
{
    switch (phase) {
    case Phase::Lexical: return "lexical";
    case Phase::Syntax: return "syntax";
    case Phase::Semantic: return "semantic";
    case Phase::Flow: return "flow";
    case Phase::Internal: return "internal";
    }
    return "internal";
}

inline const char* severityName(Severity severity)
{
    return severity == Severity::Error ? "error" : "warning";
}

class DiagnosticCollector {
public:
    void add(Phase phase, Severity severity, std::string code,
             std::string message, Span span)
    {
        items_.push_back({phase, severity, std::move(code), std::move(message), span});
        if (severity == Severity::Error) {
            ++errors_;
        } else {
            ++warnings_;
        }
        if (phase == Phase::Lexical || phase == Phase::Syntax) {
            if (severity == Severity::Error) {
                ++frontEndErrors_;
            }
        }
    }

    void error(Phase phase, std::string code, std::string message, Span span)
    {
        add(phase, Severity::Error, std::move(code), std::move(message), span);
    }

    void warning(Phase phase, std::string code, std::string message, Span span)
    {
        add(phase, Severity::Warning, std::move(code), std::move(message), span);
    }

    const std::vector<Diagnostic>& all() const { return items_; }
    std::size_t errorCount() const { return errors_; }
    std::size_t warningCount() const { return warnings_; }
    std::size_t frontEndErrorCount() const { return frontEndErrors_; }
    bool hasErrors() const { return errors_ > 0; }

    // "Syntax error at line 3, column 7: message". Flow diagnostics are part
    // of semantic analysis for the reader, so they print as "Semantic".
    static std::string format(const Diagnostic& d)
    {
        std::string label;
        switch (d.phase) {
        case Phase::Lexical: label = "Lexical"; break;
        case Phase::Syntax: label = "Syntax"; break;
        case Phase::Internal: label = "Internal"; break;
        default: label = "Semantic"; break;
        }
        label += d.severity == Severity::Error ? " error" : " warning";
        return label + " at line " + std::to_string(d.span.begin.line) +
               ", column " + std::to_string(d.span.begin.column) + ": " + d.message;
    }

private:
    std::vector<Diagnostic> items_;
    std::size_t errors_ = 0;
    std::size_t warnings_ = 0;
    std::size_t frontEndErrors_ = 0;
};

// The scanner reports lexical errors through this sink when one is set and
// prints them to stderr otherwise. Defined in lexer.l.
void setLexerDiagnostics(DiagnosticCollector* sink);

} // namespace compiler

#endif
