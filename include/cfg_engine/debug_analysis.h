#pragma once
#include "cfg_engine/cfg.h"
#include <vector>
#include <string>

namespace cfg_engine {

struct DebugIssue {
    enum Type { UNREACHABLE_CODE, ALWAYS_FALSE_CONDITION, PATH_INFO };
    Type type;
    int block_id;
    std::string description;
};

struct DebugReport {
    std::string function_name;
    std::vector<DebugIssue> issues;
    std::vector<std::vector<int>> execution_paths;
};

class DebugAnalyzer {
public:
    DebugReport analyze(const CFG& cfg);

private:
    void detectUnreachable(const CFG& cfg, DebugReport& report);
    void detectAlwaysFalse(const CFG& cfg, DebugReport& report);
    void simulateExecutionPaths(const CFG& cfg, DebugReport& report,
                                int max_paths = 10);
    void dfs(const CFG& cfg, int block_id, std::vector<int>& path,
             std::vector<bool>& visited, DebugReport& report,
             int max_paths);
};

} // namespace cfg_engine
