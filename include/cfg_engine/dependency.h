#pragma once
#include "cfg_engine/ast.h"
#include <map>
#include <set>
#include <string>
#include <vector>

namespace cfg_engine {

struct DepIssue {
    enum Type { UNUSED_FUNCTION, MISSING_DEFINITION };
    Type type;
    std::string function_name;
    std::string description;
};

struct DependencyReport {
    std::map<std::string, std::set<std::string>> call_graph;
    std::set<std::string> defined_functions;
    std::set<std::string> called_functions;
    std::vector<DepIssue> issues;
};

class DependencyAnalyzer {
public:
    DependencyReport analyze(const Program& program);

private:
    void collectDefinitions(const Program& program, DependencyReport& report);
    void collectCalls(const ASTNode& node, const std::string& caller,
                      DependencyReport& report);
    void findIssues(DependencyReport& report);
};

} // namespace cfg_engine
