#include "cfg_engine/lexer.h"
#include "cfg_engine/parser.h"
#include "cfg_engine/ir.h"
#include "cfg_engine/cfg.h"
#include "cfg_engine/dataflow.h"
#include "cfg_engine/cost_model.h"
#include "cfg_engine/optimizer.h"
#include "cfg_engine/debug_analysis.h"
#include "cfg_engine/dependency.h"
#include "cfg_engine/graphviz_export.h"
#include "cfg_engine/json_export.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <filesystem>

using namespace cfg_engine;

static std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file '" << path << "'\n";
        exit(1);
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

static void printSeparator(const std::string& title) {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "  " << title << "\n";
    std::cout << std::string(60, '=') << "\n\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: cfg_engine <input.c> [--output-dir <dir>]\n";
        return 1;
    }

    std::string input_file = argv[1];
    std::string output_dir = "output";

    for (int i = 2; i < argc; i++) {
        if (std::string(argv[i]) == "--output-dir" && i + 1 < argc) {
            output_dir = argv[++i];
        }
    }

    // Create output directory
    std::filesystem::create_directories(output_dir);

    // === 1. Read and Tokenize ===
    printSeparator("1. LEXICAL ANALYSIS");
    std::string source = readFile(input_file);
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    std::cout << "Tokenized " << tokens.size() << " tokens from '" << input_file << "'\n";

    // === 2. Parse ===
    printSeparator("2. PARSING (AST)");
    Parser parser(tokens);
    std::unique_ptr<Program> program;
    try {
        program = parser.parse();
    } catch (const ParseError& e) {
        std::cerr << "Parse error: " << e.what() << "\n";
        return 1;
    }
    std::cout << "Parsed " << program->functions.size() << " function(s):\n";
    for (auto& f : program->functions) {
        std::cout << "  - " << f->return_type << " " << f->name << "(";
        for (size_t i = 0; i < f->params.size(); i++) {
            if (i > 0) std::cout << ", ";
            std::cout << f->params[i].type << " " << f->params[i].name;
        }
        std::cout << ")\n";
    }

    // === 3. Generate IR ===
    printSeparator("3. INTERMEDIATE REPRESENTATION (3-Address Code)");
    IRGenerator ir_gen;
    auto functions_ir = ir_gen.generate(*program);
    for (auto& fir : functions_ir) {
        std::cout << "Function: " << fir.name << "\n";
        for (auto& instr : fir.instructions) {
            std::cout << instrToString(instr) << "\n";
        }
        std::cout << "\n";
    }

    // === 4. Build CFG ===
    printSeparator("4. CONTROL FLOW GRAPH");
    CFGBuilder cfg_builder;
    std::vector<CFG> cfgs;
    for (auto& fir : functions_ir) {
        CFG cfg = cfg_builder.build(fir);
        cfgs.push_back(std::move(cfg));
    }
    for (auto& cfg : cfgs) {
        std::cout << "CFG for '" << cfg.function_name << "': "
                  << cfg.blocks.size() << " basic blocks\n";
        for (auto& bb : cfg.blocks) {
            std::cout << "  Block " << bb.id << " (" << bb.label << "): "
                      << bb.instructions.size() << " instrs, succs={";
            for (size_t i = 0; i < bb.successors.size(); i++) {
                if (i > 0) std::cout << ",";
                std::cout << bb.successors[i];
            }
            std::cout << "}, preds={";
            for (size_t i = 0; i < bb.predecessors.size(); i++) {
                if (i > 0) std::cout << ",";
                std::cout << bb.predecessors[i];
            }
            std::cout << "}\n";
        }
    }

    // === 5. Data Flow Analysis ===
    printSeparator("5. DATA FLOW ANALYSIS");
    DataFlowAnalyzer dfa;
    std::vector<LivenessResult> liveness_results;
    std::vector<ReachingDefsResult> reaching_results;

    for (auto& cfg : cfgs) {
        auto liveness = dfa.computeLiveness(cfg);
        auto reaching = dfa.computeReachingDefs(cfg);
        liveness_results.push_back(liveness);
        reaching_results.push_back(reaching);

        std::cout << "Liveness for '" << cfg.function_name << "':\n";
        for (auto& bb : cfg.blocks) {
            std::cout << "  Block " << bb.id << ": in={";
            auto& lin = liveness.in[bb.id];
            bool first = true;
            for (auto& v : lin) { if (!first) std::cout << ","; std::cout << v; first = false; }
            std::cout << "} out={";
            auto& lout = liveness.out[bb.id];
            first = true;
            for (auto& v : lout) { if (!first) std::cout << ","; std::cout << v; first = false; }
            std::cout << "}\n";
        }

        std::cout << "Reaching Definitions for '" << cfg.function_name << "':\n";
        for (auto& bb : cfg.blocks) {
            std::cout << "  Block " << bb.id << ": " << reaching.in[bb.id].size()
                      << " reaching in, " << reaching.out[bb.id].size() << " reaching out\n";
        }
    }

    // === 6. Cost Model ===
    printSeparator("6. COST MODEL");
    CostModel cost_model;
    std::vector<CostReport> cost_reports;
    for (auto& cfg : cfgs) {
        auto report = cost_model.analyze(cfg);
        cost_reports.push_back(report);
        std::cout << "Cost for '" << report.function_name << "':\n";
        std::cout << "  Instructions:    " << report.instruction_count << "\n";
        std::cout << "  Basic Blocks:    " << report.basic_block_count << "\n";
        std::cout << "  Max Loop Depth:  " << report.max_loop_depth << "\n";
        std::cout << "  Branches:        " << report.branch_count << "\n";
        std::cout << "  Variables:       " << report.variable_count << "\n";
        std::cout << "  Function Calls:  " << report.function_call_count << "\n";
        std::cout << "  Cyclomatic Cmplx:" << report.cyclomatic_complexity << "\n";
    }

    // === 7. Optimization Analysis ===
    printSeparator("7. OPTIMIZATION ANALYSIS");
    Optimizer optimizer;
    std::vector<OptimizationReport> opt_reports;
    for (size_t i = 0; i < cfgs.size(); i++) {
        auto report = optimizer.analyze(cfgs[i], liveness_results[i]);
        opt_reports.push_back(report);
        std::cout << "Optimization issues for '" << report.function_name << "':\n";
        if (report.issues.empty()) {
            std::cout << "  (none detected)\n";
        }
        for (auto& issue : report.issues) {
            std::string type_str;
            switch (issue.type) {
                case OptIssue::DEAD_CODE: type_str = "DEAD CODE"; break;
                case OptIssue::REDUNDANT_COMPUTATION: type_str = "REDUNDANT"; break;
                case OptIssue::LOOP_INEFFICIENCY: type_str = "LOOP INEFF"; break;
            }
            std::cout << "  [" << type_str << "] " << issue.description << "\n";
        }
    }

    // === 8. Debug Analysis ===
    printSeparator("8. DEBUG ANALYSIS");
    DebugAnalyzer debug_analyzer;
    std::vector<DebugReport> debug_reports;
    for (auto& cfg : cfgs) {
        auto report = debug_analyzer.analyze(cfg);
        debug_reports.push_back(report);
        std::cout << "Debug analysis for '" << report.function_name << "':\n";
        for (auto& issue : report.issues) {
            std::string type_str;
            switch (issue.type) {
                case DebugIssue::UNREACHABLE_CODE: type_str = "UNREACHABLE"; break;
                case DebugIssue::ALWAYS_FALSE_CONDITION: type_str = "ALWAYS FALSE"; break;
                case DebugIssue::PATH_INFO: type_str = "PATH"; break;
            }
            std::cout << "  [" << type_str << "] " << issue.description << "\n";
        }
        std::cout << "  Execution paths found: " << report.execution_paths.size() << "\n";
        for (size_t p = 0; p < report.execution_paths.size(); p++) {
            std::cout << "    Path " << p << ": ";
            for (size_t j = 0; j < report.execution_paths[p].size(); j++) {
                if (j > 0) std::cout << " -> ";
                std::cout << "BB" << report.execution_paths[p][j];
            }
            std::cout << "\n";
        }
    }

    // === 9. Function Dependency Graph ===
    printSeparator("9. FUNCTION DEPENDENCY GRAPH");
    DependencyAnalyzer dep_analyzer;
    auto dep_report = dep_analyzer.analyze(*program);
    std::cout << "Call Graph:\n";
    for (auto& [caller, callees] : dep_report.call_graph) {
        std::cout << "  " << caller << " calls: ";
        if (callees.empty()) { std::cout << "(none)"; }
        for (auto& c : callees) std::cout << c << " ";
        std::cout << "\n";
    }
    std::cout << "\nDependency Issues:\n";
    if (dep_report.issues.empty()) {
        std::cout << "  (none)\n";
    }
    for (auto& issue : dep_report.issues) {
        std::string type_str = (issue.type == DepIssue::UNUSED_FUNCTION) ? "UNUSED" : "MISSING";
        std::cout << "  [" << type_str << "] " << issue.description << "\n";
    }

    // === 10. Export Graphviz ===
    printSeparator("10. EXPORTING RESULTS");
    GraphvizExporter gv;
    for (auto& cfg : cfgs) {
        std::string dot_file = output_dir + "/" + cfg.function_name + "_cfg.dot";
        gv.exportCFG(cfg, dot_file);
        std::cout << "Exported CFG DOT: " << dot_file << "\n";
    }
    std::string dep_dot = output_dir + "/dependency_graph.dot";
    gv.exportDependencyGraph(dep_report, dep_dot);
    std::cout << "Exported dependency DOT: " << dep_dot << "\n";

    // === 11. Export JSON Features ===
    JsonExporter json;
    std::string json_file = output_dir + "/features.json";
    json.exportFeatures(cost_reports, opt_reports, debug_reports, json_file);
    std::cout << "Exported features JSON: " << json_file << "\n";

    printSeparator("ANALYSIS COMPLETE");
    std::cout << "All outputs written to '" << output_dir << "/'\n";
    std::cout << "Run 'dot -Tpng <file>.dot -o <file>.png' to render graphs.\n";
    std::cout << "Run 'python ml/inference.py " << json_file << "' for ML predictions.\n";

    return 0;
}
