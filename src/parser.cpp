#include "cfg_engine/parser.h"
#include <sstream>

namespace cfg_engine {

Parser::Parser(const std::vector<Token>& tokens) : tokens_(tokens), pos_(0) {}

const Token& Parser::current() const { return tokens_[pos_]; }

const Token& Parser::peekAt(int offset) const {
    size_t idx = pos_ + offset;
    return idx < tokens_.size() ? tokens_[idx] : tokens_.back();
}

Token Parser::consume(TokenType expected) {
    if (current().type != expected) {
        std::ostringstream oss;
        oss << "Parse error at line " << current().line << ":" << current().column
            << ": expected " << tokenTypeToString(expected) << " but got "
            << tokenTypeToString(current().type) << " ('" << current().value << "')";
        throw ParseError(oss.str());
    }
    return consume();
}

Token Parser::consume() {
    Token t = current();
    if (pos_ < tokens_.size() - 1) pos_++;
    return t;
}

bool Parser::match(TokenType type) const { return current().type == type; }
bool Parser::check(TokenType type) const { return current().type == type; }

bool Parser::isTypeKeyword() const {
    auto t = current().type;
    return t == TokenType::INT || t == TokenType::FLOAT ||
           t == TokenType::DOUBLE || t == TokenType::CHAR || t == TokenType::VOID;
}

std::unique_ptr<Program> Parser::parse() { return parseProgram(); }

std::unique_ptr<Program> Parser::parseProgram() {
    auto program = std::make_unique<Program>();
    while (!match(TokenType::END_OF_FILE)) {
        program->functions.push_back(parseFunctionDecl());
    }
    return program;
}

std::unique_ptr<FunctionDecl> Parser::parseFunctionDecl() {
    auto func = std::make_unique<FunctionDecl>();
    func->source_line = current().line;
    Token typeToken = consume(); // type
    func->return_type = typeToken.value;
    Token nameToken = consume(TokenType::IDENTIFIER);
    func->name = nameToken.value;
    consume(TokenType::LPAREN);

    if (!match(TokenType::RPAREN)) {
        do {
            Parameter param;
            Token pType = consume();
            param.type = pType.value;
            Token pName = consume(TokenType::IDENTIFIER);
            param.name = pName.value;
            func->params.push_back(param);
        } while (match(TokenType::COMMA) && consume().type == TokenType::COMMA);
    }
    consume(TokenType::RPAREN);
    func->body = parseBlock();
    return func;
}

std::unique_ptr<Block> Parser::parseBlock() {
    auto block = std::make_unique<Block>();
    block->source_line = current().line;
    consume(TokenType::LBRACE);
    while (!match(TokenType::RBRACE) && !match(TokenType::END_OF_FILE)) {
        block->statements.push_back(parseStatement());
    }
    consume(TokenType::RBRACE);
    return block;
}

ASTPtr Parser::parseStatement() {
    if (isTypeKeyword()) return parseVarDecl();
    if (match(TokenType::IF)) return parseIfStmt();
    if (match(TokenType::WHILE)) return parseWhileStmt();
    if (match(TokenType::FOR)) return parseForStmt();
    if (match(TokenType::RETURN)) return parseReturnStmt();
    if (match(TokenType::LBRACE)) return parseBlock();
    return parseExpressionOrAssignment();
}

ASTPtr Parser::parseVarDecl() {
    auto decl = std::make_unique<VarDecl>();
    decl->source_line = current().line;
    Token typeToken = consume();
    decl->type = typeToken.value;
    Token nameToken = consume(TokenType::IDENTIFIER);
    decl->name = nameToken.value;
    if (match(TokenType::ASSIGN)) {
        consume(TokenType::ASSIGN);
        decl->init_expr = parseExpression();
    }
    consume(TokenType::SEMICOLON);
    return decl;
}

ASTPtr Parser::parseIfStmt() {
    auto stmt = std::make_unique<IfStmt>();
    stmt->source_line = current().line;
    consume(TokenType::IF);
    consume(TokenType::LPAREN);
    stmt->condition = parseExpression();
    consume(TokenType::RPAREN);

    if (match(TokenType::LBRACE)) {
        stmt->then_block = parseBlock();
    } else {
        auto block = std::make_unique<Block>();
        block->statements.push_back(parseStatement());
        stmt->then_block = std::move(block);
    }

    if (match(TokenType::ELSE)) {
        consume(TokenType::ELSE);
        if (match(TokenType::LBRACE)) {
            stmt->else_block = parseBlock();
        } else {
            auto block = std::make_unique<Block>();
            block->statements.push_back(parseStatement());
            stmt->else_block = std::move(block);
        }
    }
    return stmt;
}

ASTPtr Parser::parseWhileStmt() {
    auto stmt = std::make_unique<WhileStmt>();
    stmt->source_line = current().line;
    consume(TokenType::WHILE);
    consume(TokenType::LPAREN);
    stmt->condition = parseExpression();
    consume(TokenType::RPAREN);
    if (match(TokenType::LBRACE)) {
        stmt->body = parseBlock();
    } else {
        auto block = std::make_unique<Block>();
        block->statements.push_back(parseStatement());
        stmt->body = std::move(block);
    }
    return stmt;
}

ASTPtr Parser::parseForStmt() {
    auto stmt = std::make_unique<ForStmt>();
    stmt->source_line = current().line;
    consume(TokenType::FOR);
    consume(TokenType::LPAREN);

    // Init: either var decl or assignment/expression
    if (isTypeKeyword()) {
        stmt->init = parseVarDecl(); // consumes semicolon
    } else {
        stmt->init = parseExpressionOrAssignment(); // consumes semicolon
    }

    // Condition
    stmt->condition = parseExpression();
    consume(TokenType::SEMICOLON);

    // Update: assignment or expression (no semicolon)
    if (match(TokenType::IDENTIFIER) && peekAt(1).type == TokenType::ASSIGN) {
        auto assign = std::make_unique<Assignment>();
        assign->source_line = current().line;
        Token name = consume(TokenType::IDENTIFIER);
        assign->target = name.value;
        consume(TokenType::ASSIGN);
        assign->expr = parseExpression();
        stmt->update = std::move(assign);
    } else {
        auto expr_stmt = std::make_unique<ExprStmt>();
        expr_stmt->expr = parseExpression();
        stmt->update = std::move(expr_stmt);
    }
    consume(TokenType::RPAREN);

    if (match(TokenType::LBRACE)) {
        stmt->body = parseBlock();
    } else {
        auto block = std::make_unique<Block>();
        block->statements.push_back(parseStatement());
        stmt->body = std::move(block);
    }
    return stmt;
}

ASTPtr Parser::parseReturnStmt() {
    auto stmt = std::make_unique<ReturnStmt>();
    stmt->source_line = current().line;
    consume(TokenType::RETURN);
    if (!match(TokenType::SEMICOLON)) {
        stmt->expr = parseExpression();
    }
    consume(TokenType::SEMICOLON);
    return stmt;
}

ASTPtr Parser::parseExpressionOrAssignment() {
    int line = current().line;
    // Check if this is an assignment: identifier = expr ;
    if (match(TokenType::IDENTIFIER) && peekAt(1).type == TokenType::ASSIGN) {
        auto assign = std::make_unique<Assignment>();
        assign->source_line = line;
        Token name = consume(TokenType::IDENTIFIER);
        assign->target = name.value;
        consume(TokenType::ASSIGN);
        assign->expr = parseExpression();
        consume(TokenType::SEMICOLON);
        return assign;
    }

    // Otherwise, expression statement
    auto stmt = std::make_unique<ExprStmt>();
    stmt->source_line = line;
    stmt->expr = parseExpression();
    consume(TokenType::SEMICOLON);
    return stmt;
}

ASTPtr Parser::parseExpression() { return parseLogicalOr(); }

ASTPtr Parser::parseLogicalOr() {
    auto left = parseLogicalAnd();
    while (match(TokenType::OR)) {
        auto expr = std::make_unique<BinaryExpr>();
        expr->source_line = current().line;
        consume();
        expr->op = "||";
        expr->left = std::move(left);
        expr->right = parseLogicalAnd();
        left = std::move(expr);
    }
    return left;
}

ASTPtr Parser::parseLogicalAnd() {
    auto left = parseComparison();
    while (match(TokenType::AND)) {
        auto expr = std::make_unique<BinaryExpr>();
        expr->source_line = current().line;
        consume();
        expr->op = "&&";
        expr->left = std::move(left);
        expr->right = parseComparison();
        left = std::move(expr);
    }
    return left;
}

ASTPtr Parser::parseComparison() {
    auto left = parseAdditive();
    if (match(TokenType::EQ) || match(TokenType::NEQ) ||
        match(TokenType::LT) || match(TokenType::GT) ||
        match(TokenType::LE) || match(TokenType::GE)) {
        auto expr = std::make_unique<BinaryExpr>();
        expr->source_line = current().line;
        Token op = consume();
        expr->op = op.value;
        expr->left = std::move(left);
        expr->right = parseAdditive();
        left = std::move(expr);
    }
    return left;
}

ASTPtr Parser::parseAdditive() {
    auto left = parseMultiplicative();
    while (match(TokenType::PLUS) || match(TokenType::MINUS)) {
        auto expr = std::make_unique<BinaryExpr>();
        expr->source_line = current().line;
        Token op = consume();
        expr->op = op.value;
        expr->left = std::move(left);
        expr->right = parseMultiplicative();
        left = std::move(expr);
    }
    return left;
}

ASTPtr Parser::parseMultiplicative() {
    auto left = parseUnary();
    while (match(TokenType::STAR) || match(TokenType::SLASH) || match(TokenType::PERCENT)) {
        auto expr = std::make_unique<BinaryExpr>();
        expr->source_line = current().line;
        Token op = consume();
        expr->op = op.value;
        expr->left = std::move(left);
        expr->right = parseUnary();
        left = std::move(expr);
    }
    return left;
}

ASTPtr Parser::parseUnary() {
    if (match(TokenType::MINUS) || match(TokenType::NOT)) {
        auto expr = std::make_unique<UnaryExpr>();
        expr->source_line = current().line;
        Token op = consume();
        expr->op = op.value;
        expr->operand = parseUnary();
        return expr;
    }
    return parsePrimary();
}

ASTPtr Parser::parsePrimary() {
    if (match(TokenType::NUMBER)) {
        Token t = consume();
        auto lit = std::make_unique<NumberLiteral>(std::stoi(t.value));
        lit->source_line = t.line;
        return lit;
    }
    if (match(TokenType::IDENTIFIER)) {
        Token name = consume();
        // Function call
        if (match(TokenType::LPAREN)) {
            auto call = std::make_unique<CallExpr>();
            call->source_line = name.line;
            call->func_name = name.value;
            consume(TokenType::LPAREN);
            if (!match(TokenType::RPAREN)) {
                call->args.push_back(parseExpression());
                while (match(TokenType::COMMA)) {
                    consume(TokenType::COMMA);
                    call->args.push_back(parseExpression());
                }
            }
            consume(TokenType::RPAREN);
            return call;
        }
        auto ref = std::make_unique<VarRef>(name.value);
        ref->source_line = name.line;
        return ref;
    }
    if (match(TokenType::LPAREN)) {
        consume(TokenType::LPAREN);
        auto expr = parseExpression();
        consume(TokenType::RPAREN);
        return expr;
    }

    std::ostringstream oss;
    oss << "Parse error at line " << current().line << ":" << current().column
        << ": unexpected token '" << current().value << "'";
    throw ParseError(oss.str());
}

} // namespace cfg_engine
