#include "cfg_engine/optimizer.h"
#include <map>

namespace cfg_engine {

OptimizationReport Optimizer::analyze(const CFG& cfg, const LivenessResult& liveness) {
    OptimizationReport report;
    report.function_name = cfg.function_name;
    detectDeadCode(cfg, liveness, report);
    detectRedundantComputation(cfg, report);
    detectLoopInefficiency(cfg, report);
    return report;
}

void Optimizer::detectDeadCode(const CFG& cfg, const LivenessResult& liveness,
                                OptimizationReport& report) {
    for (auto& bb : cfg.blocks) {
        auto outIt = liveness.out.find(bb.id);
        if (outIt == liveness.out.end()) continue;

        // Walk backwards through the block tracking live variables
        std::set<std::string> live = outIt->second;

        for (int i = (int)bb.instructions.size() - 1; i >= 0; i--) {
            auto& instr = bb.instructions[i];
            std::string def;

            // Get defined variable
            switch (instr.op) {
                case IROp::ADD: case IROp::SUB: case IROp::MUL: case IROp::DIV: case IROp::MOD:
                case IROp::LT: case IROp::GT: case IROp::LE: case IROp::GE:
                case IROp::EQ: case IROp::NEQ: case IROp::AND: case IROp::OR:
                case IROp::NEG: case IROp::NOT:
                case IROp::ASSIGN: case IROp::LOAD_CONST:
                    def = instr.result;
                    break;
                case IROp::CALL:
                    def = instr.result;
                    break;
                default:
                    break;
            }

            // If a variable is defined but not live afterward, it's dead code
            if (!def.empty() && live.find(def) == live.end() &&
                instr.op != IROp::CALL) { // Don't flag calls as dead (side effects)
                OptIssue issue;
                issue.type = OptIssue::DEAD_CODE;
                issue.block_id = bb.id;
                issue.instr_index = i;
                issue.description = "Variable '" + def + "' defined but never used after (block "
                                    + std::to_string(bb.id) + ", instr " + std::to_string(i) + ")";
                report.issues.push_back(issue);
            }

            // Update liveness: remove def, add uses
            if (!def.empty()) live.erase(def);
            auto addVar = [&](const std::string& s) {
                if (!s.empty() && !std::isdigit(s[0]) && s[0] != '-') live.insert(s);
            };
            addVar(instr.arg1);
            addVar(instr.arg2);
        }
    }
}

void Optimizer::detectRedundantComputation(const CFG& cfg, OptimizationReport& report) {
    // Detect common subexpressions within each block
    for (auto& bb : cfg.blocks) {
        // Map from (op, arg1, arg2) -> first occurrence index
        std::map<std::tuple<IROp, std::string, std::string>, int> seen;
        // Track which variables have been redefined
        std::set<std::string> redefined;

        for (int i = 0; i < (int)bb.instructions.size(); i++) {
            auto& instr = bb.instructions[i];

            // Only check arithmetic/comparison operations
            bool isComputation = false;
            switch (instr.op) {
                case IROp::ADD: case IROp::SUB: case IROp::MUL: case IROp::DIV: case IROp::MOD:
                case IROp::LT: case IROp::GT: case IROp::LE: case IROp::GE:
                case IROp::EQ: case IROp::NEQ:
                    isComputation = true;
                    break;
                default:
                    break;
            }

            if (isComputation) {
                auto key = std::make_tuple(instr.op, instr.arg1, instr.arg2);
                auto it = seen.find(key);
                if (it != seen.end()) {
                    // Check that operands haven't been redefined
                    if (redefined.find(instr.arg1) == redefined.end() &&
                        redefined.find(instr.arg2) == redefined.end()) {
                        OptIssue issue;
                        issue.type = OptIssue::REDUNDANT_COMPUTATION;
                        issue.block_id = bb.id;
                        issue.instr_index = i;
                        issue.description = "Redundant computation: " + instr.arg1 + " "
                                            + irOpToString(instr.op) + " " + instr.arg2
                                            + " already computed at instr " + std::to_string(it->second);
                        report.issues.push_back(issue);
                    }
                } else {
                    seen[key] = i;
                }
            }

            // Track redefined variables
            if (!instr.result.empty()) redefined.insert(instr.result);
        }
    }
}

void Optimizer::detectLoopInefficiency(const CFG& cfg, OptimizationReport& report) {
    // Detect loop-invariant code: computations inside loops whose operands
    // are defined outside the loop (i.e., not modified inside the loop body)
    for (auto& bb : cfg.blocks) {
        // Find variables defined in this block
        std::set<std::string> definedInBlock;
        for (auto& instr : bb.instructions) {
            if (!instr.result.empty()) definedInBlock.insert(instr.result);
        }

        for (int i = 0; i < (int)bb.instructions.size(); i++) {
            auto& instr = bb.instructions[i];
            if (instr.loop_depth <= 0) continue;

            // Check if this is a computation whose operands are not from this block
            bool isComputation = false;
            switch (instr.op) {
                case IROp::ADD: case IROp::SUB: case IROp::MUL: case IROp::DIV: case IROp::MOD:
                    isComputation = true;
                    break;
                default:
                    break;
            }

            if (isComputation) {
                bool arg1Invariant = definedInBlock.find(instr.arg1) == definedInBlock.end();
                bool arg2Invariant = definedInBlock.find(instr.arg2) == definedInBlock.end();

                if (arg1Invariant && arg2Invariant) {
                    OptIssue issue;
                    issue.type = OptIssue::LOOP_INEFFICIENCY;
                    issue.block_id = bb.id;
                    issue.instr_index = i;
                    issue.description = "Loop-invariant computation at depth "
                                        + std::to_string(instr.loop_depth) + ": "
                                        + instr.arg1 + " " + irOpToString(instr.op) + " "
                                        + instr.arg2 + " can be hoisted";
                    report.issues.push_back(issue);
                }
            }
        }
    }
}

} 
