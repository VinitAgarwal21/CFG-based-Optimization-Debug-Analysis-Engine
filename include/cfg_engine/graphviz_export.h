#pragma once
#include "cfg_engine/cfg.h"
#include "cfg_engine/dependency.h"
#include <string>

namespace cfg_engine {

class GraphvizExporter {
public:
    void exportCFG(const CFG& cfg, const std::string& filename);
    void exportDependencyGraph(const DependencyReport& deps,
                               const std::string& filename);
};

} // namespace cfg_engine
