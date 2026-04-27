#include "cfg_engine/json_export.h"
#include <fstream>

namespace cfg_engine {

void JsonExporter::exportFeatures(const std::vector<CostReport>& costs,
                                   const std::vector<OptimizationReport>& opts,
                                   const std::vector<DebugReport>& debugs,
                                   const std::string& filename) {
    std::ofstream out(filename);
    out << "{\n  \"functions\": [\n";

    for (size_t i = 0; i < costs.size(); i++) {
        auto& cost = costs[i];

        // Find matching optimization report
        int dead_code_count = 0;
        int redundant_count = 0;
        int loop_ineff_count = 0;
        for (auto& opt : opts) {
            if (opt.function_name == cost.function_name) {
                for (auto& issue : opt.issues) {
                    switch (issue.type) {
                        case OptIssue::DEAD_CODE: dead_code_count++; break;
                        case OptIssue::REDUNDANT_COMPUTATION: redundant_count++; break;
                        case OptIssue::LOOP_INEFFICIENCY: loop_ineff_count++; break;
                    }
                }
            }
        }

        // Find matching debug report
        bool has_unreachable = false;
        int path_count = 0;
        for (auto& dbg : debugs) {
            if (dbg.function_name == cost.function_name) {
                for (auto& issue : dbg.issues) {
                    if (issue.type == DebugIssue::UNREACHABLE_CODE) has_unreachable = true;
                }
                path_count = (int)dbg.execution_paths.size();
            }
        }

        out << "    {\n";
        out << "      \"name\": \"" << cost.function_name << "\",\n";
        out << "      \"instruction_count\": " << cost.instruction_count << ",\n";
        out << "      \"basic_block_count\": " << cost.basic_block_count << ",\n";
        out << "      \"max_loop_depth\": " << cost.max_loop_depth << ",\n";
        out << "      \"branch_count\": " << cost.branch_count << ",\n";
        out << "      \"variable_count\": " << cost.variable_count << ",\n";
        out << "      \"function_call_count\": " << cost.function_call_count << ",\n";
        out << "      \"cyclomatic_complexity\": " << cost.cyclomatic_complexity << ",\n";
        out << "      \"dead_code_count\": " << dead_code_count << ",\n";
        out << "      \"redundant_computation_count\": " << redundant_count << ",\n";
        out << "      \"loop_inefficiency_count\": " << loop_ineff_count << ",\n";
        out << "      \"has_unreachable_code\": " << (has_unreachable ? "true" : "false") << ",\n";
        out << "      \"execution_path_count\": " << path_count << "\n";
        out << "    }";
        if (i + 1 < costs.size()) out << ",";
        out << "\n";
    }

    out << "  ]\n}\n";
    out.close();
}

} // namespace cfg_engine
