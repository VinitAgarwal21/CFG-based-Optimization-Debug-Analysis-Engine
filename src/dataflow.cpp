#include "cfg_engine/dataflow.h"
#include <algorithm>
#include <iterator>

namespace cfg_engine {

// Returns variables used (read) by an instruction
std::set<std::string> DataFlowAnalyzer::getUsedVars(const IRInstr& instr) {
    std::set<std::string> used;
    auto isVar = [](const std::string& s) {
        return !s.empty() && !std::isdigit(s[0]) && s[0] != '-';
    };

    switch (instr.op) {
        case IROp::ADD: case IROp::SUB: case IROp::MUL: case IROp::DIV: case IROp::MOD:
        case IROp::LT: case IROp::GT: case IROp::LE: case IROp::GE:
        case IROp::EQ: case IROp::NEQ: case IROp::AND: case IROp::OR:
            if (isVar(instr.arg1)) used.insert(instr.arg1);
            if (isVar(instr.arg2)) used.insert(instr.arg2);
            break;
        case IROp::NEG: case IROp::NOT:
            if (isVar(instr.arg1)) used.insert(instr.arg1);
            break;
        case IROp::ASSIGN:
            if (isVar(instr.arg1)) used.insert(instr.arg1);
            break;
        case IROp::IF_GOTO: case IROp::IF_FALSE_GOTO:
            if (isVar(instr.arg1)) used.insert(instr.arg1);
            break;
        case IROp::PARAM:
            if (isVar(instr.arg1)) used.insert(instr.arg1);
            break;
        case IROp::RETURN:
            if (isVar(instr.arg1)) used.insert(instr.arg1);
            break;
        default:
            break;
    }
    return used;
}

// Returns the variable defined (written) by an instruction, or empty
std::string DataFlowAnalyzer::getDefinedVar(const IRInstr& instr) {
    switch (instr.op) {
        case IROp::ADD: case IROp::SUB: case IROp::MUL: case IROp::DIV: case IROp::MOD:
        case IROp::LT: case IROp::GT: case IROp::LE: case IROp::GE:
        case IROp::EQ: case IROp::NEQ: case IROp::AND: case IROp::OR:
        case IROp::NEG: case IROp::NOT:
        case IROp::ASSIGN: case IROp::LOAD_CONST: case IROp::CALL:
            return instr.result;
        default:
            return "";
    }
}

LivenessResult DataFlowAnalyzer::computeLiveness(const CFG& cfg) {
    LivenessResult result;

    // Compute gen and kill sets for each block
    for (auto& bb : cfg.blocks) {
        std::set<std::string> gen, kill;
        // Process instructions in forward order to determine gen/kill
        for (auto& instr : bb.instructions) {
            auto used = getUsedVars(instr);
            for (auto& v : used) {
                if (kill.find(v) == kill.end()) gen.insert(v);
            }
            std::string def = getDefinedVar(instr);
            if (!def.empty()) kill.insert(def);
        }
        result.gen[bb.id] = gen;
        result.kill[bb.id] = kill;
        result.in[bb.id] = {};
        result.out[bb.id] = {};
    }

    // Iterative backward dataflow analysis
    bool changed = true;
    while (changed) {
        changed = false;
        // Process blocks in reverse order
        for (int i = (int)cfg.blocks.size() - 1; i >= 0; i--) {
            auto& bb = cfg.blocks[i];
            // out[B] = union of in[S] for all successors S
            std::set<std::string> newOut;
            for (int succ : bb.successors) {
                newOut.insert(result.in[succ].begin(), result.in[succ].end());
            }
            // in[B] = gen[B] union (out[B] - kill[B])
            std::set<std::string> diff;
            std::set_difference(newOut.begin(), newOut.end(),
                                result.kill[bb.id].begin(), result.kill[bb.id].end(),
                                std::inserter(diff, diff.begin()));
            std::set<std::string> newIn = result.gen[bb.id];
            newIn.insert(diff.begin(), diff.end());

            if (newIn != result.in[bb.id] || newOut != result.out[bb.id]) {
                changed = true;
                result.in[bb.id] = newIn;
                result.out[bb.id] = newOut;
            }
        }
    }

    return result;
}

std::set<Definition> DataFlowAnalyzer::getAllDefinitions(const CFG& cfg) {
    std::set<Definition> all;
    for (auto& bb : cfg.blocks) {
        for (int i = 0; i < (int)bb.instructions.size(); i++) {
            std::string def = getDefinedVar(bb.instructions[i]);
            if (!def.empty()) {
                all.insert(Definition{def, bb.id, i});
            }
        }
    }
    return all;
}

ReachingDefsResult DataFlowAnalyzer::computeReachingDefs(const CFG& cfg) {
    ReachingDefsResult result;
    auto allDefs = getAllDefinitions(cfg);

    // Compute gen and kill sets
    for (auto& bb : cfg.blocks) {
        std::set<Definition> gen, kill;
        // gen[B] = last definition of each variable in B
        std::map<std::string, Definition> lastDef;
        for (int i = 0; i < (int)bb.instructions.size(); i++) {
            std::string def = getDefinedVar(bb.instructions[i]);
            if (!def.empty()) {
                lastDef[def] = Definition{def, bb.id, i};
            }
        }
        for (auto& [var, d] : lastDef) {
            gen.insert(d);
        }

        // kill[B] = all definitions of same variables in OTHER blocks
        for (auto& d : allDefs) {
            if (d.block_id != bb.id) {
                for (auto& [var, _] : lastDef) {
                    if (d.variable == var) kill.insert(d);
                }
            }
        }

        result.gen[bb.id] = gen;
        result.kill[bb.id] = kill;
        result.in[bb.id] = {};
        result.out[bb.id] = gen;
    }

    // Iterative forward dataflow analysis
    bool changed = true;
    while (changed) {
        changed = false;
        for (auto& bb : cfg.blocks) {
            // in[B] = union of out[P] for all predecessors P
            std::set<Definition> newIn;
            for (int pred : bb.predecessors) {
                newIn.insert(result.out[pred].begin(), result.out[pred].end());
            }
            // out[B] = gen[B] union (in[B] - kill[B])
            std::set<Definition> diff;
            std::set_difference(newIn.begin(), newIn.end(),
                                result.kill[bb.id].begin(), result.kill[bb.id].end(),
                                std::inserter(diff, diff.begin()));
            std::set<Definition> newOut = result.gen[bb.id];
            newOut.insert(diff.begin(), diff.end());

            if (newIn != result.in[bb.id] || newOut != result.out[bb.id]) {
                changed = true;
                result.in[bb.id] = newIn;
                result.out[bb.id] = newOut;
            }
        }
    }

    return result;
}

} // namespace cfg_engine
