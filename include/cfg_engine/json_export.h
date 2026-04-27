#pragma once
#include "cfg_engine/cost_model.h"
#include "cfg_engine/optimizer.h"
#include "cfg_engine/debug_analysis.h"
#include <vector>
#include <string>

namespace cfg_engine {

class JsonExporter {
public:
    void exportFeatures(const std::vector<CostReport>& costs,
                        const std::vector<OptimizationReport>& opts,
                        const std::vector<DebugReport>& debugs,
                        const std::string& filename);
};

} // namespace cfg_engine
