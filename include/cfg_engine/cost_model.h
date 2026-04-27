#pragma once
#include "cfg_engine/cfg.h"
#include <string>

namespace cfg_engine {

struct CostReport {
    std::string function_name;
    int instruction_count = 0;
    int basic_block_count = 0;
    int max_loop_depth = 0;
    int branch_count = 0;
    int variable_count = 0;
    int function_call_count = 0;
    int cyclomatic_complexity = 0;
};

class CostModel {
public:
    CostReport analyze(const CFG& cfg);
};

} // namespace cfg_engine
