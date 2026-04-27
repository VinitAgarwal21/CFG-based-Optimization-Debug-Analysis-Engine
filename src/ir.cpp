#include "cfg_engine/ir.h"
#include <sstream>
#include <unordered_map>

namespace cfg_engine {

std::string irOpToString(IROp op) {
    static const std::unordered_map<int, std::string> names = {
        {(int)IROp::ADD, "ADD"}, {(int)IROp::SUB, "SUB"},
        {(int)IROp::MUL, "MUL"}, {(int)IROp::DIV, "DIV"},
        {(int)IROp::MOD, "MOD"}, {(int)IROp::NEG, "NEG"},
        {(int)IROp::NOT, "NOT"}, {(int)IROp::LT, "LT"},
        {(int)IROp::GT, "GT"}, {(int)IROp::LE, "LE"},
        {(int)IROp::GE, "GE"}, {(int)IROp::EQ, "EQ"},
        {(int)IROp::NEQ, "NEQ"}, {(int)IROp::AND, "AND"},
        {(int)IROp::OR, "OR"}, {(int)IROp::ASSIGN, "ASSIGN"},
        {(int)IROp::LOAD_CONST, "LOAD_CONST"}, {(int)IROp::LABEL, "LABEL"},
        {(int)IROp::GOTO, "GOTO"}, {(int)IROp::IF_GOTO, "IF_GOTO"},
        {(int)IROp::IF_FALSE_GOTO, "IF_FALSE_GOTO"}, {(int)IROp::PARAM, "PARAM"},
        {(int)IROp::CALL, "CALL"}, {(int)IROp::RETURN, "RETURN"},
        {(int)IROp::FUNC_BEGIN, "FUNC_BEGIN"}, {(int)IROp::FUNC_END, "FUNC_END"},
        {(int)IROp::NOP, "NOP"}
    };
    auto it = names.find((int)op);
    return it != names.end() ? it->second : "UNKNOWN";
}

std::string instrToString(const IRInstr& i) {
    std::ostringstream oss;
    switch (i.op) {
        case IROp::ADD: case IROp::SUB: case IROp::MUL: case IROp::DIV: case IROp::MOD:
        case IROp::LT: case IROp::GT: case IROp::LE: case IROp::GE:
        case IROp::EQ: case IROp::NEQ: case IROp::AND: case IROp::OR:
            oss << "  " << i.result << " = " << i.arg1 << " " << irOpToString(i.op) << " " << i.arg2;
            break;
        case IROp::NEG: case IROp::NOT:
            oss << "  " << i.result << " = " << irOpToString(i.op) << " " << i.arg1;
            break;
        case IROp::ASSIGN:
            oss << "  " << i.result << " = " << i.arg1;
            break;
        case IROp::LOAD_CONST:
            oss << "  " << i.result << " = " << i.arg1;
            break;
        case IROp::LABEL:
            oss << i.label << ":";
            break;
        case IROp::GOTO:
            oss << "  goto " << i.label;
            break;
        case IROp::IF_GOTO:
            oss << "  if " << i.arg1 << " goto " << i.label;
            break;
        case IROp::IF_FALSE_GOTO:
            oss << "  ifFalse " << i.arg1 << " goto " << i.label;
            break;
        case IROp::PARAM:
            oss << "  param " << i.arg1;
            break;
        case IROp::CALL:
            if (!i.result.empty())
                oss << "  " << i.result << " = call " << i.label << ", " << i.arg2;
            else
                oss << "  call " << i.label << ", " << i.arg2;
            break;
        case IROp::RETURN:
            oss << "  return" << (i.arg1.empty() ? "" : " " + i.arg1);
            break;
        case IROp::FUNC_BEGIN:
            oss << "FUNC_BEGIN " << i.label;
            break;
        case IROp::FUNC_END:
            oss << "FUNC_END " << i.label;
            break;
        case IROp::NOP:
            oss << "  nop";
            break;
    }
    return oss.str();
}

// IR Generator

std::string IRGenerator::newTemp() { return "_t" + std::to_string(temp_counter_++); }
std::string IRGenerator::newLabel() { return "_L" + std::to_string(label_counter_++); }

void IRGenerator::emit(IRInstr instr) {
    instr.loop_depth = current_loop_depth_;
    current_instrs_.push_back(std::move(instr));
}

std::vector<FunctionIR> IRGenerator::generate(const Program& program) {
    std::vector<FunctionIR> result;
    for (auto& func : program.functions) {
        FunctionIR fir;
        fir.name = func->name;
        fir.return_type = func->return_type;
        for (auto& p : func->params) fir.params.push_back(p.name);
        generateFunction(*func, fir);
        result.push_back(std::move(fir));
    }
    return result;
}

void IRGenerator::generateFunction(const FunctionDecl& func, FunctionIR& out) {
    current_instrs_.clear();

    IRInstr begin{};
    begin.op = IROp::FUNC_BEGIN;
    begin.label = func.name;
    begin.source_line = func.source_line;
    emit(begin);

    IRInstr entry_label{};
    entry_label.op = IROp::LABEL;
    entry_label.label = func.name + "_entry";
    entry_label.source_line = func.source_line;
    emit(entry_label);

    if (func.body) {
        generateBlock(static_cast<const Block&>(*func.body));
    }

    // Ensure there's a return at the end for void functions
    if (current_instrs_.empty() || current_instrs_.back().op != IROp::RETURN) {
        IRInstr ret{};
        ret.op = IROp::RETURN;
        emit(ret);
    }

    IRInstr end{};
    end.op = IROp::FUNC_END;
    end.label = func.name;
    emit(end);

    out.instructions = std::move(current_instrs_);
}

void IRGenerator::generateBlock(const Block& block) {
    for (auto& stmt : block.statements) {
        generateStmt(*stmt);
    }
}

void IRGenerator::generateStmt(const ASTNode& node) {
    switch (node.kind) {
        case NodeKind::VAR_DECL: {
            auto& decl = static_cast<const VarDecl&>(node);
            if (decl.init_expr) {
                std::string val = generateExpr(*decl.init_expr);
                IRInstr instr{};
                instr.op = IROp::ASSIGN;
                instr.result = decl.name;
                instr.arg1 = val;
                instr.source_line = node.source_line;
                emit(instr);
            }
            break;
        }
        case NodeKind::ASSIGNMENT: {
            auto& assign = static_cast<const Assignment&>(node);
            std::string val = generateExpr(*assign.expr);
            IRInstr instr{};
            instr.op = IROp::ASSIGN;
            instr.result = assign.target;
            instr.arg1 = val;
            instr.source_line = node.source_line;
            emit(instr);
            break;
        }
        case NodeKind::IF_STMT: {
            auto& ifStmt = static_cast<const IfStmt&>(node);
            std::string cond = generateExpr(*ifStmt.condition);
            std::string elseLabel = newLabel();
            std::string endLabel = newLabel();

            IRInstr branch{};
            branch.op = IROp::IF_FALSE_GOTO;
            branch.arg1 = cond;
            branch.label = ifStmt.else_block ? elseLabel : endLabel;
            branch.source_line = node.source_line;
            emit(branch);

            generateStmt(*ifStmt.then_block);

            if (ifStmt.else_block) {
                IRInstr skip{};
                skip.op = IROp::GOTO;
                skip.label = endLabel;
                emit(skip);

                IRInstr elseLbl{};
                elseLbl.op = IROp::LABEL;
                elseLbl.label = elseLabel;
                emit(elseLbl);

                generateStmt(*ifStmt.else_block);
            }

            IRInstr endLbl{};
            endLbl.op = IROp::LABEL;
            endLbl.label = endLabel;
            emit(endLbl);
            break;
        }
        case NodeKind::WHILE_STMT: {
            auto& whileStmt = static_cast<const WhileStmt&>(node);
            std::string startLabel = newLabel();
            std::string endLabel = newLabel();

            IRInstr startLbl{};
            startLbl.op = IROp::LABEL;
            startLbl.label = startLabel;
            emit(startLbl);

            current_loop_depth_++;
            std::string cond = generateExpr(*whileStmt.condition);

            IRInstr branch{};
            branch.op = IROp::IF_FALSE_GOTO;
            branch.arg1 = cond;
            branch.label = endLabel;
            branch.source_line = node.source_line;
            emit(branch);

            generateStmt(*whileStmt.body);

            IRInstr back{};
            back.op = IROp::GOTO;
            back.label = startLabel;
            emit(back);

            IRInstr endLbl{};
            endLbl.op = IROp::LABEL;
            endLbl.label = endLabel;
            emit(endLbl);
            current_loop_depth_--;
            break;
        }
        case NodeKind::FOR_STMT: {
            auto& forStmt = static_cast<const ForStmt&>(node);
            if (forStmt.init) generateStmt(*forStmt.init);

            std::string startLabel = newLabel();
            std::string endLabel = newLabel();

            IRInstr startLbl{};
            startLbl.op = IROp::LABEL;
            startLbl.label = startLabel;
            emit(startLbl);

            current_loop_depth_++;
            std::string cond = generateExpr(*forStmt.condition);

            IRInstr branch{};
            branch.op = IROp::IF_FALSE_GOTO;
            branch.arg1 = cond;
            branch.label = endLabel;
            branch.source_line = node.source_line;
            emit(branch);

            generateStmt(*forStmt.body);
            if (forStmt.update) generateStmt(*forStmt.update);

            IRInstr back{};
            back.op = IROp::GOTO;
            back.label = startLabel;
            emit(back);

            IRInstr endLbl{};
            endLbl.op = IROp::LABEL;
            endLbl.label = endLabel;
            emit(endLbl);
            current_loop_depth_--;
            break;
        }
        case NodeKind::RETURN_STMT: {
            auto& ret = static_cast<const ReturnStmt&>(node);
            IRInstr instr{};
            instr.op = IROp::RETURN;
            instr.source_line = node.source_line;
            if (ret.expr) {
                instr.arg1 = generateExpr(*ret.expr);
            }
            emit(instr);
            break;
        }
        case NodeKind::EXPR_STMT: {
            auto& exprStmt = static_cast<const ExprStmt&>(node);
            if (exprStmt.expr) generateExpr(*exprStmt.expr);
            break;
        }
        case NodeKind::BLOCK: {
            generateBlock(static_cast<const Block&>(node));
            break;
        }
        default:
            break;
    }
}

static const std::unordered_map<std::string, IROp> binOpMap = {
    {"+", IROp::ADD}, {"-", IROp::SUB}, {"*", IROp::MUL},
    {"/", IROp::DIV}, {"%", IROp::MOD}, {"<", IROp::LT},
    {">", IROp::GT}, {"<=", IROp::LE}, {">=", IROp::GE},
    {"==", IROp::EQ}, {"!=", IROp::NEQ}, {"&&", IROp::AND},
    {"||", IROp::OR}
};

std::string IRGenerator::generateExpr(const ASTNode& node) {
    switch (node.kind) {
        case NodeKind::NUMBER_LITERAL: {
            auto& lit = static_cast<const NumberLiteral&>(node);
            std::string temp = newTemp();
            IRInstr instr{};
            instr.op = IROp::LOAD_CONST;
            instr.result = temp;
            instr.arg1 = std::to_string(lit.value);
            instr.source_line = node.source_line;
            emit(instr);
            return temp;
        }
        case NodeKind::VAR_REF: {
            auto& ref = static_cast<const VarRef&>(node);
            return ref.name;
        }
        case NodeKind::BINARY_EXPR: {
            auto& bin = static_cast<const BinaryExpr&>(node);
            std::string left = generateExpr(*bin.left);
            std::string right = generateExpr(*bin.right);
            std::string temp = newTemp();
            IRInstr instr{};
            auto it = binOpMap.find(bin.op);
            instr.op = it != binOpMap.end() ? it->second : IROp::ADD;
            instr.result = temp;
            instr.arg1 = left;
            instr.arg2 = right;
            instr.source_line = node.source_line;
            emit(instr);
            return temp;
        }
        case NodeKind::UNARY_EXPR: {
            auto& un = static_cast<const UnaryExpr&>(node);
            std::string operand = generateExpr(*un.operand);
            std::string temp = newTemp();
            IRInstr instr{};
            instr.op = (un.op == "-") ? IROp::NEG : IROp::NOT;
            instr.result = temp;
            instr.arg1 = operand;
            instr.source_line = node.source_line;
            emit(instr);
            return temp;
        }
        case NodeKind::CALL_EXPR: {
            auto& call = static_cast<const CallExpr&>(node);
            for (auto& arg : call.args) {
                std::string val = generateExpr(*arg);
                IRInstr param{};
                param.op = IROp::PARAM;
                param.arg1 = val;
                param.source_line = node.source_line;
                emit(param);
            }
            std::string temp = newTemp();
            IRInstr instr{};
            instr.op = IROp::CALL;
            instr.result = temp;
            instr.label = call.func_name;
            instr.arg2 = std::to_string(call.args.size());
            instr.source_line = node.source_line;
            emit(instr);
            return temp;
        }
        default:
            return "";
    }
}

} // namespace cfg_engine
