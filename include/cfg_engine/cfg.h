#pragma once
#include "cfg_engine/ir.h"
#include <vector>
#include <set>
#include <string>

namespace cfg_engine {

struct BasicBlock {
    int id;
    std::string label;
    std::vector<IRInstr> instructions;
    std::vector<int> successors;
    std::vector<int> predecessors;
};

struct CFG {
    std::string function_name;
    std::vector<BasicBlock> blocks;
    int entry_block = 0;
};

class CFGBuilder {
public:
    CFG build(const FunctionIR& func_ir);

private:
    void createBlocks(const std::vector<IRInstr>& instrs, CFG& cfg);
    void createEdges(CFG& cfg);
    int findBlockByLabel(const CFG& cfg, const std::string& label) const;
};

} // namespace cfg_engine
