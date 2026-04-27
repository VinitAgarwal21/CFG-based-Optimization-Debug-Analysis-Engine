#pragma once
#include "cfg_engine/lexer.h"
#include "cfg_engine/ast.h"
#include <vector>
#include <memory>
#include <stdexcept>

namespace cfg_engine {

class ParseError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens);
    std::unique_ptr<Program> parse();

private:
    std::vector<Token> tokens_;
    size_t pos_;

    const Token& current() const;
    const Token& peekAt(int offset) const;
    Token consume(TokenType expected);
    Token consume();
    bool match(TokenType type) const;
    bool check(TokenType type) const;
    bool isTypeKeyword() const;

    std::unique_ptr<Program> parseProgram();
    std::unique_ptr<FunctionDecl> parseFunctionDecl();
    std::unique_ptr<Block> parseBlock();
    ASTPtr parseStatement();
    ASTPtr parseVarDecl();
    ASTPtr parseIfStmt();
    ASTPtr parseWhileStmt();
    ASTPtr parseForStmt();
    ASTPtr parseReturnStmt();
    ASTPtr parseExpressionOrAssignment();

    ASTPtr parseExpression();
    ASTPtr parseLogicalOr();
    ASTPtr parseLogicalAnd();
    ASTPtr parseComparison();
    ASTPtr parseAdditive();
    ASTPtr parseMultiplicative();
    ASTPtr parseUnary();
    ASTPtr parsePrimary();
};

} // namespace cfg_engine
