#include "cfg_engine/cost_model.h"
#include <set>
#include <algorithm>

namespace cfg_engine {

CostReport CostModel::analyze(const CFG& cfg) {
    CostReport report;
    report.function_name = cfg.function_name;
    report.basic_block_count = (int)cfg.blocks.size();

    std::set<std::string> variables;
    int max_depth = 0;

    for (auto& bb : cfg.blocks) {
        for (auto& instr : bb.instructions) {
            // Skip metadata instructions
            if (instr.op == IROp::LABEL || instr.op == IROp::NOP) continue;
            report.instruction_count++;

            // Track loop depth
            if (instr.loop_depth > max_depth) max_depth = instr.loop_depth;

            // Count branches
            if (instr.op == IROp::IF_GOTO || instr.op == IROp::IF_FALSE_GOTO) {
                report.branch_count++;
            }

            // Count function calls
            if (instr.op == IROp::CALL) {
                report.function_call_count++;
            }

            // Collect variables (exclude temporaries starting with _t)
            auto collect = [&](const std::string& s) {
                if (!s.empty() && !std::isdigit(s[0]) && s[0] != '-' &&
                    s.substr(0, 2) != "_t" && s.substr(0, 2) != "_L") {
                    variables.insert(s);
                }
            };
            collect(instr.result);
            collect(instr.arg1);
            collect(instr.arg2);
        }
    }

    report.max_loop_depth = max_depth;
    report.variable_count = (int)variables.size();

    // Cyclomatic complexity: E - N + 2
    int edges = 0;
    for (auto& bb : cfg.blocks) edges += (int)bb.successors.size();
    int nodes = (int)cfg.blocks.size();
    report.cyclomatic_complexity = edges - nodes + 2;
    if (report.cyclomatic_complexity < 1) report.cyclomatic_complexity = 1;

    return report;
}

} // namespace cfg_engine
