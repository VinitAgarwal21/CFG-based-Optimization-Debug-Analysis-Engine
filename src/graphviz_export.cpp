#include "cfg_engine/graphviz_export.h"
#include "cfg_engine/ir.h"
#include <fstream>
#include <sstream>

namespace cfg_engine {

static std::string escapeLabel(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '<': out += "\\<"; break;
            case '>': out += "\\>"; break;
            case '{': out += "\\{"; break;
            case '}': out += "\\}"; break;
            case '|': out += "\\|"; break;
            default: out += c;
        }
    }
    return out;
}

void GraphvizExporter::exportCFG(const CFG& cfg, const std::string& filename) {
    std::ofstream out(filename);
    out << "digraph CFG_" << cfg.function_name << " {\n";
    out << "  rankdir=TB;\n";
    out << "  node [shape=record, fontname=\"Courier\", fontsize=10];\n";
    out << "  edge [fontname=\"Courier\", fontsize=9];\n\n";

    for (auto& bb : cfg.blocks) {
        out << "  BB" << bb.id << " [label=\"{";
        out << escapeLabel(bb.label) << ":\\l";
        for (auto& instr : bb.instructions) {
            if (instr.op == IROp::LABEL) continue;
            out << escapeLabel(instrToString(instr)) << "\\l";
        }
        out << "}\"];\n";
    }

    out << "\n";
    for (auto& bb : cfg.blocks) {
        for (int succ : bb.successors) {
            out << "  BB" << bb.id << " -> BB" << succ;
            // Label conditional edges
            if (!bb.instructions.empty()) {
                auto& last = bb.instructions.back();
                if (last.op == IROp::IF_FALSE_GOTO || last.op == IROp::IF_GOTO) {
                    if (succ == (int)bb.id + 1)
                        out << " [label=\"fall\", style=dashed]";
                    else
                        out << " [label=\"jump\"]";
                }
            }
            out << ";\n";
        }
    }

    out << "}\n";
    out.close();
}

void GraphvizExporter::exportDependencyGraph(const DependencyReport& deps,
                                              const std::string& filename) {
    std::ofstream out(filename);
    out << "digraph DependencyGraph {\n";
    out << "  rankdir=LR;\n";
    out << "  node [shape=box, fontname=\"Courier\", fontsize=11, style=filled, fillcolor=lightyellow];\n\n";

    for (auto& func : deps.defined_functions) {
        bool unused = false;
        for (auto& issue : deps.issues) {
            if (issue.type == DepIssue::UNUSED_FUNCTION && issue.function_name == func) {
                unused = true;
                break;
            }
        }
        if (unused)
            out << "  \"" << func << "\" [fillcolor=lightcoral, label=\"" << func << " (unused)\"];\n";
        else
            out << "  \"" << func << "\";\n";
    }

    // Show missing definitions in a different style
    for (auto& issue : deps.issues) {
        if (issue.type == DepIssue::MISSING_DEFINITION) {
            out << "  \"" << issue.function_name
                << "\" [fillcolor=lightgray, style=\"filled,dashed\", label=\""
                << issue.function_name << " (missing)\"];\n";
        }
    }

    out << "\n";
    for (auto& [caller, callees] : deps.call_graph) {
        for (auto& callee : callees) {
            out << "  \"" << caller << "\" -> \"" << callee << "\";\n";
        }
    }

    out << "}\n";
    out.close();
}

} // namespace cfg_engine
