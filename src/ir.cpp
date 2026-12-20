/*
 * Quadruple formatting and structural verification. See ir.hpp.
 */
#include "ir.hpp"

#include <map>
#include <set>

namespace compiler {

const char* opcodeName(Opcode op)
{
    switch (op) {
    case Opcode::ASSIGN: return "ASSIGN";
    case Opcode::ADD: return "ADD";
    case Opcode::SUB: return "SUB";
    case Opcode::MUL: return "MUL";
    case Opcode::DIV: return "DIV";
    case Opcode::MOD: return "MOD";
    case Opcode::LT: return "LT";
    case Opcode::LE: return "LE";
    case Opcode::GT: return "GT";
    case Opcode::GE: return "GE";
    case Opcode::EQ: return "EQ";
    case Opcode::NE: return "NE";
    case Opcode::NEG: return "NEG";
    case Opcode::NOT: return "NOT";
    case Opcode::I2F: return "I2F";
    case Opcode::LABEL: return "LABEL";
    case Opcode::JMP: return "JMP";
    case Opcode::JMP_IF_FALSE: return "JMP_IF_FALSE";
    case Opcode::JMP_IF_TRUE: return "JMP_IF_TRUE";
    case Opcode::PARAM: return "PARAM";
    case Opcode::ARG: return "ARG";
    case Opcode::CALL: return "CALL";
    case Opcode::RET: return "RET";
    case Opcode::CLASS: return "CLASS";
    case Opcode::FIELD: return "FIELD";
    case Opcode::OBJ_NEW: return "OBJ_NEW";
    case Opcode::LOAD_FIELD: return "LOAD_FIELD";
    case Opcode::STORE_FIELD: return "STORE_FIELD";
    case Opcode::CALL_METHOD: return "CALL_METHOD";
    case Opcode::CALL_CTOR: return "CALL_CTOR";
    }
    return "?";
}

namespace {

std::string operandText(const Operand& operand)
{
    return operand.isNone() ? "_" : operand.text;
}

bool isCall(Opcode op)
{
    return op == Opcode::CALL || op == Opcode::CALL_METHOD || op == Opcode::CALL_CTOR;
}

bool isJump(Opcode op)
{
    return op == Opcode::JMP || op == Opcode::JMP_IF_FALSE || op == Opcode::JMP_IF_TRUE;
}

} // namespace

std::string formatQuad(const Quad& quad)
{
    return std::string("(") + opcodeName(quad.op) + ", " + operandText(quad.a) + ", " +
           operandText(quad.b) + ", " + operandText(quad.result) + ")";
}

std::string formatProgram(const ProgramIR& program)
{
    std::string text;
    if (!program.layout.empty()) {
        text += "[layout]\n";
        for (const auto& quad : program.layout) {
            text += formatQuad(quad) + "\n";
        }
    }
    for (const auto& region : program.regions) {
        if (region.kind == "main") {
            text += "[main]\n";
        } else {
            text += "[" + region.kind + " " + region.name + "]\n";
        }
        for (const auto& quad : region.quads) {
            text += formatQuad(quad) + "\n";
        }
    }
    return text;
}

std::vector<std::string> verifyIr(const ProgramIR& program)
{
    std::vector<std::string> problems;

    for (const auto& region : program.regions) {
        std::set<std::string> labels;
        std::set<std::string> defined;
        const std::string where = "region '" + region.name + "': ";

        for (const auto& quad : region.quads) {
            if (quad.op == Opcode::LABEL) {
                if (!labels.insert(quad.result.text).second) {
                    problems.push_back(where + "label " + quad.result.text + " defined twice");
                }
            }
            if (quad.result.kind == OperandKind::Temp) {
                defined.insert(quad.result.text);
            }
        }

        int run = 0;
        for (const auto& quad : region.quads) {
            if (isJump(quad.op) && labels.count(quad.result.text) == 0) {
                problems.push_back(where + "jump to undefined label " + quad.result.text);
            }

            for (const Operand* operand : {&quad.a, &quad.b}) {
                if (operand->kind == OperandKind::Temp && defined.count(operand->text) == 0) {
                    problems.push_back(where + "temporary " + operand->text + " is never defined");
                }
            }

            if (quad.op == Opcode::ARG) {
                if (quad.b.kind != OperandKind::Slot || quad.b.text != std::to_string(run)) {
                    problems.push_back(where + "ARG slot " + quad.b.text + " out of order");
                }
                ++run;
            } else if (isCall(quad.op)) {
                const int count = quad.b.kind == OperandKind::Count ? std::stoi(quad.b.text) : -1;
                if (count != run) {
                    problems.push_back(where + formatQuad(quad) + " expects " +
                                       std::to_string(count) + " ARG instructions, found " +
                                       std::to_string(run));
                }
                run = 0;
            } else if (run != 0) {
                problems.push_back(where + "ARG run is not immediately followed by a call");
                run = 0;
            }
        }
        if (run != 0) {
            problems.push_back(where + "ARG run at the end of the region has no call");
        }
    }
    return problems;
}

} // namespace compiler
