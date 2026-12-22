/*
 * CoreLang intermediate representation: quadruples.
 *
 * Every instruction is (op, arg1, arg2, result). A ProgramIR holds the class
 * layout table plus separate regions: region 0 is the top-level program, the
 * others are one per function, method and constructor. Temporaries and labels
 * are allocated per region. The representation is independent of the AST and
 * of the parser; see docs/phase2/IR.md for the meaning of each opcode.
 */
#ifndef CORELANG_IR_HPP
#define CORELANG_IR_HPP

#include <string>
#include <vector>

#include "diagnostics.hpp"

namespace compiler {

enum class Opcode {
    ASSIGN,
    ADD, SUB, MUL, DIV, MOD,
    LT, LE, GT, GE, EQ, NE,
    NEG, NOT, I2F,
    LABEL, JMP, JMP_IF_FALSE, JMP_IF_TRUE,
    PARAM, ARG, CALL, RET,
    CLASS, FIELD, OBJ_NEW, LOAD_FIELD, STORE_FIELD, CALL_METHOD, CALL_CTOR
};

enum class OperandKind {
    None,    // printed as _
    Int,     // typed literals
    Float,
    Bool,
    String,
    Char,
    Symbol,  // resolved variable, constant, parameter, object, function (id = symbol id)
    Temp,    // compiler temporary
    Label,   // region-local jump target
    Class,   // class name
    Member,  // Class.member
    Slot,    // argument or parameter slot number
    Count    // argument count
};

struct Operand {
    OperandKind kind = OperandKind::None;
    std::string text;  // canonical printable spelling
    int id = -1;       // symbol id for Symbol operands where applicable

    static Operand none() { return Operand(); }
    static Operand make(OperandKind kind, std::string text, int id = -1)
    {
        Operand operand;
        operand.kind = kind;
        operand.text = std::move(text);
        operand.id = id;
        return operand;
    }

    bool isNone() const { return kind == OperandKind::None; }
    bool isLiteral() const
    {
        return kind == OperandKind::Int || kind == OperandKind::Float ||
               kind == OperandKind::Bool || kind == OperandKind::String || kind == OperandKind::Char;
    }
};

struct Quad {
    Opcode op = Opcode::ASSIGN;
    Operand a;
    Operand b;
    Operand result;
    Span span;
};

struct IrRegion {
    std::string name;
    std::string kind;  // "main", "function", "method" or "constructor"
    int symbol = -1;   // callable symbol id, or -1 for the top level
    std::vector<Quad> quads;
};

struct ProgramIR {
    std::vector<Quad> layout;      // CLASS and FIELD entries
    std::vector<IrRegion> regions; // regions[0] is the top-level program
};

const char* opcodeName(Opcode op);

// "(ADD, a#1, 2, t1)"
std::string formatQuad(const Quad& quad);

// The whole program as text: a [layout] section, then one section per region
// ([main], [function f], [method C.m], [constructor C.C]), one quadruple per line.
std::string formatProgram(const ProgramIR& program);

// Structural checks: unique and resolved labels, ARG runs that match their
// call, temporaries defined somewhere in their region. Returns one message
// per problem; an empty result means the IR is well formed.
std::vector<std::string> verifyIr(const ProgramIR& program);

} // namespace compiler

#endif
