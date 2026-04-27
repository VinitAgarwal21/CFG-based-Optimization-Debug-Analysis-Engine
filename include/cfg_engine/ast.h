#pragma once
#include <string>
#include <vector>
#include <memory>

namespace cfg_engine {

struct ASTNode;
using ASTPtr = std::unique_ptr<ASTNode>;

enum class NodeKind {
    PROGRAM, FUNCTION_DECL, BLOCK,
    VAR_DECL, ASSIGNMENT, IF_STMT, WHILE_STMT, FOR_STMT,
    RETURN_STMT, EXPR_STMT,
    BINARY_EXPR, UNARY_EXPR, CALL_EXPR,
    NUMBER_LITERAL, VAR_REF
};

struct ASTNode {
    NodeKind kind;
    int source_line = 0;
    virtual ~ASTNode() = default;
protected:
    ASTNode(NodeKind k) : kind(k) {}
};

struct Parameter {
    std::string type;
    std::string name;
};

struct FunctionDecl;
struct Block;

struct Program : ASTNode {
    std::vector<std::unique_ptr<FunctionDecl>> functions;
    Program() : ASTNode(NodeKind::PROGRAM) {}
};

struct FunctionDecl : ASTNode {
    std::string return_type;
    std::string name;
    std::vector<Parameter> params;
    ASTPtr body;
    FunctionDecl() : ASTNode(NodeKind::FUNCTION_DECL) {}
};

struct Block : ASTNode {
    std::vector<ASTPtr> statements;
    Block() : ASTNode(NodeKind::BLOCK) {}
};

struct VarDecl : ASTNode {
    std::string type;
    std::string name;
    ASTPtr init_expr;
    VarDecl() : ASTNode(NodeKind::VAR_DECL) {}
};

struct Assignment : ASTNode {
    std::string target;
    ASTPtr expr;
    Assignment() : ASTNode(NodeKind::ASSIGNMENT) {}
};

struct IfStmt : ASTNode {
    ASTPtr condition;
    ASTPtr then_block;
    ASTPtr else_block;
    IfStmt() : ASTNode(NodeKind::IF_STMT) {}
};

struct WhileStmt : ASTNode {
    ASTPtr condition;
    ASTPtr body;
    WhileStmt() : ASTNode(NodeKind::WHILE_STMT) {}
};

struct ForStmt : ASTNode {
    ASTPtr init;
    ASTPtr condition;
    ASTPtr update;
    ASTPtr body;
    ForStmt() : ASTNode(NodeKind::FOR_STMT) {}
};

struct ReturnStmt : ASTNode {
    ASTPtr expr;
    ReturnStmt() : ASTNode(NodeKind::RETURN_STMT) {}
};

struct ExprStmt : ASTNode {
    ASTPtr expr;
    ExprStmt() : ASTNode(NodeKind::EXPR_STMT) {}
};

struct BinaryExpr : ASTNode {
    std::string op;
    ASTPtr left;
    ASTPtr right;
    BinaryExpr() : ASTNode(NodeKind::BINARY_EXPR) {}
};

struct UnaryExpr : ASTNode {
    std::string op;
    ASTPtr operand;
    UnaryExpr() : ASTNode(NodeKind::UNARY_EXPR) {}
};

struct CallExpr : ASTNode {
    std::string func_name;
    std::vector<ASTPtr> args;
    CallExpr() : ASTNode(NodeKind::CALL_EXPR) {}
};

struct NumberLiteral : ASTNode {
    int value;
    NumberLiteral() : ASTNode(NodeKind::NUMBER_LITERAL), value(0) {}
    explicit NumberLiteral(int v) : ASTNode(NodeKind::NUMBER_LITERAL), value(v) {}
};

struct VarRef : ASTNode {
    std::string name;
    VarRef() : ASTNode(NodeKind::VAR_REF) {}
    explicit VarRef(const std::string& n) : ASTNode(NodeKind::VAR_REF), name(n) {}
};

} // namespace cfg_engine
