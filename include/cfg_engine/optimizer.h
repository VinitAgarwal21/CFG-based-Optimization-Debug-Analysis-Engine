#pragma once
#include "cfg_engine/cfg.h"
#include "cfg_engine/dataflow.h"
#include <vector>
#include <string>

namespace cfg_engine {

struct OptIssue {
    enum Type { DEAD_CODE, REDUNDANT_COMPUTATION, LOOP_INEFFICIENCY };
    Type type;
    int block_id;
    int instr_index;
    std::string description;
};

struct OptimizationReport {
    std::string function_name;
    std::vector<OptIssue> issues;
};

class Optimizer {
public:
    OptimizationReport analyze(const CFG& cfg, const LivenessResult& liveness);

private:
    void detectDeadCode(const CFG& cfg, const LivenessResult& liveness,
                        OptimizationReport& report);
    void detectRedundantComputation(const CFG& cfg,
                                    OptimizationReport& report);
    void detectLoopInefficiency(const CFG& cfg,
                                OptimizationReport& report);
};

} // namespace cfg_engine
