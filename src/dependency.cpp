#include "cfg_engine/dependency.h"

namespace cfg_engine {

DependencyReport DependencyAnalyzer::analyze(const Program& program) {
    DependencyReport report;
    collectDefinitions(program, report);
    for (auto& func : program.functions) {
        collectCalls(*func->body, func->name, report);
    }
    findIssues(report);
    return report;
}

void DependencyAnalyzer::collectDefinitions(const Program& program,
                                             DependencyReport& report) {
    for (auto& func : program.functions) {
        report.defined_functions.insert(func->name);
        report.call_graph[func->name]; // ensure entry exists
    }
}

void DependencyAnalyzer::collectCalls(const ASTNode& node, const std::string& caller,
                                       DependencyReport& report) {
    switch (node.kind) {
        case NodeKind::BLOCK: {
            auto& block = static_cast<const Block&>(node);
            for (auto& stmt : block.statements) {
                collectCalls(*stmt, caller, report);
            }
            break;
        }
        case NodeKind::CALL_EXPR: {
            auto& call = static_cast<const CallExpr&>(node);
            report.call_graph[caller].insert(call.func_name);
            report.called_functions.insert(call.func_name);
            for (auto& arg : call.args) {
                collectCalls(*arg, caller, report);
            }
            break;
        }
        case NodeKind::VAR_DECL: {
            auto& decl = static_cast<const VarDecl&>(node);
            if (decl.init_expr) collectCalls(*decl.init_expr, caller, report);
            break;
        }
        case NodeKind::ASSIGNMENT: {
            auto& assign = static_cast<const Assignment&>(node);
            if (assign.expr) collectCalls(*assign.expr, caller, report);
            break;
        }
        case NodeKind::IF_STMT: {
            auto& ifStmt = static_cast<const IfStmt&>(node);
            collectCalls(*ifStmt.condition, caller, report);
            collectCalls(*ifStmt.then_block, caller, report);
            if (ifStmt.else_block) collectCalls(*ifStmt.else_block, caller, report);
            break;
        }
        case NodeKind::WHILE_STMT: {
            auto& whileStmt = static_cast<const WhileStmt&>(node);
            collectCalls(*whileStmt.condition, caller, report);
            collectCalls(*whileStmt.body, caller, report);
            break;
        }
        case NodeKind::FOR_STMT: {
            auto& forStmt = static_cast<const ForStmt&>(node);
            if (forStmt.init) collectCalls(*forStmt.init, caller, report);
            if (forStmt.condition) collectCalls(*forStmt.condition, caller, report);
            if (forStmt.update) collectCalls(*forStmt.update, caller, report);
            if (forStmt.body) collectCalls(*forStmt.body, caller, report);
            break;
        }
        case NodeKind::RETURN_STMT: {
            auto& ret = static_cast<const ReturnStmt&>(node);
            if (ret.expr) collectCalls(*ret.expr, caller, report);
            break;
        }
        case NodeKind::EXPR_STMT: {
            auto& expr_stmt = static_cast<const ExprStmt&>(node);
            if (expr_stmt.expr) collectCalls(*expr_stmt.expr, caller, report);
            break;
        }
        case NodeKind::BINARY_EXPR: {
            auto& bin = static_cast<const BinaryExpr&>(node);
            collectCalls(*bin.left, caller, report);
            collectCalls(*bin.right, caller, report);
            break;
        }
        case NodeKind::UNARY_EXPR: {
            auto& un = static_cast<const UnaryExpr&>(node);
            collectCalls(*un.operand, caller, report);
            break;
        }
        default:
            break;
    }
}

void DependencyAnalyzer::findIssues(DependencyReport& report) {
    // Unused functions: defined but never called (except main)
    for (auto& func : report.defined_functions) {
        if (func == "main") continue;
        if (report.called_functions.find(func) == report.called_functions.end()) {
            DepIssue issue;
            issue.type = DepIssue::UNUSED_FUNCTION;
            issue.function_name = func;
            issue.description = "Function '" + func + "' is defined but never called";
            report.issues.push_back(issue);
        }
    }

    // Missing definitions: called but not defined (and not a known stdlib function)
    static const std::set<std::string> stdlib = {"printf", "scanf", "malloc", "free",
                                                   "exit", "abs", "sqrt", "pow"};
    for (auto& func : report.called_functions) {
        if (report.defined_functions.find(func) == report.defined_functions.end() &&
            stdlib.find(func) == stdlib.end()) {
            DepIssue issue;
            issue.type = DepIssue::MISSING_DEFINITION;
            issue.function_name = func;
            issue.description = "Function '" + func + "' is called but not defined";
            report.issues.push_back(issue);
        }
    }
}

} // namespace cfg_engine
