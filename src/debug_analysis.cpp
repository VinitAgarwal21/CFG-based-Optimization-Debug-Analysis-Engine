#include "cfg_engine/debug_analysis.h"
#include <algorithm>

namespace cfg_engine {

DebugReport DebugAnalyzer::analyze(const CFG& cfg) {
    DebugReport report;
    report.function_name = cfg.function_name;
    detectUnreachable(cfg, report);
    detectAlwaysFalse(cfg, report);
    simulateExecutionPaths(cfg, report, 10);
    return report;
}

void DebugAnalyzer::detectUnreachable(const CFG& cfg, DebugReport& report) {
    if (cfg.blocks.empty()) return;

    // BFS from entry block to find reachable blocks
    std::vector<bool> reachable(cfg.blocks.size(), false);
    std::vector<int> queue;
    queue.push_back(cfg.entry_block);
    reachable[cfg.entry_block] = true;

    size_t front = 0;
    while (front < queue.size()) {
        int curr = queue[front++];
        for (int succ : cfg.blocks[curr].successors) {
            if (!reachable[succ]) {
                reachable[succ] = true;
                queue.push_back(succ);
            }
        }
    }

    for (int i = 0; i < (int)cfg.blocks.size(); i++) {
        if (!reachable[i]) {
            DebugIssue issue;
            issue.type = DebugIssue::UNREACHABLE_CODE;
            issue.block_id = i;
            issue.description = "Block " + std::to_string(i)
                                + " (" + cfg.blocks[i].label + ") is unreachable";
            report.issues.push_back(issue);
        }
    }
}

void DebugAnalyzer::detectAlwaysFalse(const CFG& cfg, DebugReport& report) {
    // Simple constant-folding check: look for IF_FALSE_GOTO where the condition
    // is a comparison of two constants
    for (auto& bb : cfg.blocks) {
        for (int i = 0; i < (int)bb.instructions.size(); i++) {
            auto& instr = bb.instructions[i];
            if (instr.op != IROp::IF_FALSE_GOTO && instr.op != IROp::IF_GOTO) continue;

            // Look backward to find the instruction that defined the condition variable
            std::string condVar = instr.arg1;
            for (int j = i - 1; j >= 0; j--) {
                auto& prev = bb.instructions[j];
                if (prev.result != condVar) continue;

                // Check if both operands are constants
                bool arg1Const = !prev.arg1.empty() && (std::isdigit(prev.arg1[0]) || prev.arg1[0] == '-');
                bool arg2Const = !prev.arg2.empty() && (std::isdigit(prev.arg2[0]) || prev.arg2[0] == '-');

                if (arg1Const && arg2Const) {
                    int v1 = std::stoi(prev.arg1);
                    int v2 = std::stoi(prev.arg2);
                    bool result = false;

                    switch (prev.op) {
                        case IROp::LT:  result = v1 < v2;  break;
                        case IROp::GT:  result = v1 > v2;  break;
                        case IROp::LE:  result = v1 <= v2; break;
                        case IROp::GE:  result = v1 >= v2; break;
                        case IROp::EQ:  result = v1 == v2; break;
                        case IROp::NEQ: result = v1 != v2; break;
                        default: continue;
                    }

                    if (!result && instr.op == IROp::IF_GOTO) {
                        DebugIssue issue;
                        issue.type = DebugIssue::ALWAYS_FALSE_CONDITION;
                        issue.block_id = bb.id;
                        issue.description = "Condition '" + prev.arg1 + " "
                                            + irOpToString(prev.op) + " " + prev.arg2
                                            + "' is always false — branch never taken";
                        report.issues.push_back(issue);
                    }
                    if (result && instr.op == IROp::IF_FALSE_GOTO) {
                        // Condition always true, the false branch is never taken
                    }
                    if (!result && instr.op == IROp::IF_FALSE_GOTO) {
                        DebugIssue issue;
                        issue.type = DebugIssue::ALWAYS_FALSE_CONDITION;
                        issue.block_id = bb.id;
                        issue.description = "Condition '" + prev.arg1 + " "
                                            + irOpToString(prev.op) + " " + prev.arg2
                                            + "' is always false — body never executed";
                        report.issues.push_back(issue);
                    }
                }
                break;
            }
        }
    }
}

void DebugAnalyzer::simulateExecutionPaths(const CFG& cfg, DebugReport& report,
                                            int max_paths) {
    if (cfg.blocks.empty()) return;
    std::vector<int> path;
    std::vector<bool> visited(cfg.blocks.size(), false);
    dfs(cfg, cfg.entry_block, path, visited, report, max_paths);
}

void DebugAnalyzer::dfs(const CFG& cfg, int block_id, std::vector<int>& path,
                         std::vector<bool>& visited, DebugReport& report,
                         int max_paths) {
    if ((int)report.execution_paths.size() >= max_paths) return;
    if (block_id < 0 || block_id >= (int)cfg.blocks.size()) return;
    if (visited[block_id]) return;

    visited[block_id] = true;
    path.push_back(block_id);

    auto& bb = cfg.blocks[block_id];
    if (bb.successors.empty()) {
        // Terminal block — save path
        report.execution_paths.push_back(path);
    } else {
        for (int succ : bb.successors) {
            dfs(cfg, succ, path, visited, report, max_paths);
        }
    }

    path.pop_back();
    visited[block_id] = false;
}

} // namespace cfg_engine
