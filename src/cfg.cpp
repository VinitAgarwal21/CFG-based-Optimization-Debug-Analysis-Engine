#include "cfg_engine/cfg.h"
#include <algorithm>

namespace cfg_engine {

CFG CFGBuilder::build(const FunctionIR& func_ir) {
    CFG cfg;
    cfg.function_name = func_ir.name;

    // Filter out FUNC_BEGIN and FUNC_END — they're metadata, not control flow
    std::vector<IRInstr> instrs;
    for (auto& i : func_ir.instructions) {
        if (i.op != IROp::FUNC_BEGIN && i.op != IROp::FUNC_END) {
            instrs.push_back(i);
        }
    }

    if (instrs.empty()) {
        BasicBlock bb;
        bb.id = 0;
        bb.label = "empty";
        cfg.blocks.push_back(bb);
        return cfg;
    }

    createBlocks(instrs, cfg);
    createEdges(cfg);
    return cfg;
}

void CFGBuilder::createBlocks(const std::vector<IRInstr>& instrs, CFG& cfg) {
    // Identify leaders: indices that start new basic blocks
    std::set<int> leaders;
    leaders.insert(0); // First instruction is always a leader

    for (int i = 0; i < (int)instrs.size(); i++) {
        auto op = instrs[i].op;
        if (op == IROp::LABEL) {
            leaders.insert(i);
        }
        if (op == IROp::GOTO || op == IROp::IF_GOTO || op == IROp::IF_FALSE_GOTO || op == IROp::RETURN) {
            if (i + 1 < (int)instrs.size()) {
                leaders.insert(i + 1);
            }
        }
    }

    // Create basic blocks
    std::vector<int> sorted_leaders(leaders.begin(), leaders.end());
    std::sort(sorted_leaders.begin(), sorted_leaders.end());

    for (int idx = 0; idx < (int)sorted_leaders.size(); idx++) {
        BasicBlock bb;
        bb.id = idx;

        int start = sorted_leaders[idx];
        int end = (idx + 1 < (int)sorted_leaders.size()) ? sorted_leaders[idx + 1] : (int)instrs.size();

        // If the first instruction is a LABEL, use it as the block label
        if (instrs[start].op == IROp::LABEL) {
            bb.label = instrs[start].label;
        } else {
            bb.label = "BB" + std::to_string(idx);
        }

        for (int i = start; i < end; i++) {
            bb.instructions.push_back(instrs[i]);
        }
        cfg.blocks.push_back(bb);
    }
}

void CFGBuilder::createEdges(CFG& cfg) {
    for (int i = 0; i < (int)cfg.blocks.size(); i++) {
        auto& bb = cfg.blocks[i];
        if (bb.instructions.empty()) continue;

        auto& last = bb.instructions.back();

        switch (last.op) {
            case IROp::GOTO: {
                int target = findBlockByLabel(cfg, last.label);
                if (target >= 0) {
                    bb.successors.push_back(target);
                    cfg.blocks[target].predecessors.push_back(i);
                }
                break;
            }
            case IROp::IF_GOTO: {
                int target = findBlockByLabel(cfg, last.label);
                if (target >= 0) {
                    bb.successors.push_back(target);
                    cfg.blocks[target].predecessors.push_back(i);
                }
                // Fall-through
                if (i + 1 < (int)cfg.blocks.size()) {
                    bb.successors.push_back(i + 1);
                    cfg.blocks[i + 1].predecessors.push_back(i);
                }
                break;
            }
            case IROp::IF_FALSE_GOTO: {
                int target = findBlockByLabel(cfg, last.label);
                if (target >= 0) {
                    bb.successors.push_back(target);
                    cfg.blocks[target].predecessors.push_back(i);
                }
                // Fall-through
                if (i + 1 < (int)cfg.blocks.size()) {
                    bb.successors.push_back(i + 1);
                    cfg.blocks[i + 1].predecessors.push_back(i);
                }
                break;
            }
            case IROp::RETURN:
                // No successors
                break;
            default:
                // Fall-through to next block
                if (i + 1 < (int)cfg.blocks.size()) {
                    bb.successors.push_back(i + 1);
                    cfg.blocks[i + 1].predecessors.push_back(i);
                }
                break;
        }
    }
}

int CFGBuilder::findBlockByLabel(const CFG& cfg, const std::string& label) const {
    for (int i = 0; i < (int)cfg.blocks.size(); i++) {
        if (cfg.blocks[i].label == label) return i;
        // Also check if the first instruction is a LABEL with this name
        for (auto& instr : cfg.blocks[i].instructions) {
            if (instr.op == IROp::LABEL && instr.label == label) return i;
        }
    }
    return -1;
}

} // namespace cfg_engine
