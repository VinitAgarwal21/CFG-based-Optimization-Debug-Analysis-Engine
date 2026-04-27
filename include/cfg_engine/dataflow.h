#pragma once
#include "cfg_engine/cfg.h"
#include <map>
#include <set>
#include <string>

namespace cfg_engine {

struct LivenessResult {
    std::map<int, std::set<std::string>> in;
    std::map<int, std::set<std::string>> out;
    std::map<int, std::set<std::string>> gen;
    std::map<int, std::set<std::string>> kill;
};

struct Definition {
    std::string variable;
    int block_id;
    int instr_index;

    bool operator<(const Definition& o) const {
        if (variable != o.variable) return variable < o.variable;
        if (block_id != o.block_id) return block_id < o.block_id;
        return instr_index < o.instr_index;
    }
    bool operator==(const Definition& o) const {
        return variable == o.variable && block_id == o.block_id
            && instr_index == o.instr_index;
    }
};

struct ReachingDefsResult {
    std::map<int, std::set<Definition>> in;
    std::map<int, std::set<Definition>> out;
    std::map<int, std::set<Definition>> gen;
    std::map<int, std::set<Definition>> kill;
};

class DataFlowAnalyzer {
public:
    LivenessResult computeLiveness(const CFG& cfg);
    ReachingDefsResult computeReachingDefs(const CFG& cfg);

private:
    std::set<std::string> getUsedVars(const IRInstr& instr);
    std::string getDefinedVar(const IRInstr& instr);
    std::set<Definition> getAllDefinitions(const CFG& cfg);
};

} // namespace cfg_engine
