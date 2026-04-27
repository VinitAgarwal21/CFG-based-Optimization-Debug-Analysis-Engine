#pragma once
#include "cfg_engine/ast.h"
#include <vector>
#include <string>

namespace cfg_engine {

enum class IROp {
    ADD, SUB, MUL, DIV, MOD,
    NEG, NOT,
    LT, GT, LE, GE, EQ, NEQ,
    AND, OR,
    ASSIGN, LOAD_CONST,
    LABEL, GOTO, IF_GOTO, IF_FALSE_GOTO,
    PARAM, CALL, RETURN,
    FUNC_BEGIN, FUNC_END,
    NOP
};

struct IRInstr {
    IROp op;
    std::string result;
    std::string arg1;
    std::string arg2;
    std::string label;
    int source_line = 0;
    int loop_depth = 0;
};

struct FunctionIR {
    std::string name;
    std::string return_type;
    std::vector<std::string> params;
    std::vector<IRInstr> instructions;
};

std::string irOpToString(IROp op);
std::string instrToString(const IRInstr& instr);

class IRGenerator {
public:
    std::vector<FunctionIR> generate(const Program& program);

private:
    int temp_counter_ = 0;
    int label_counter_ = 0;
    int current_loop_depth_ = 0;
    std::vector<IRInstr> current_instrs_;

    std::string newTemp();
    std::string newLabel();
    void emit(IRInstr instr);

    void generateFunction(const FunctionDecl& func, FunctionIR& out);
    void generateBlock(const Block& block);
    void generateStmt(const ASTNode& node);
    std::string generateExpr(const ASTNode& node);
};

} // namespace cfg_engine
