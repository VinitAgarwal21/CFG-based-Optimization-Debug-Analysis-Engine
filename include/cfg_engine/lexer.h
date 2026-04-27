#pragma once
#include <string>
#include <vector>

namespace cfg_engine {

enum class TokenType {
    INT, FLOAT, DOUBLE, CHAR, VOID,
    IF, ELSE, WHILE, FOR, RETURN,
    NUMBER, IDENTIFIER,
    PLUS, MINUS, STAR, SLASH, PERCENT,
    ASSIGN, EQ, NEQ, LT, GT, LE, GE,
    AND, OR, NOT,
    LPAREN, RPAREN, LBRACE, RBRACE,
    SEMICOLON, COMMA,
    END_OF_FILE, UNKNOWN
};

struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;
};

std::string tokenTypeToString(TokenType type);

class Lexer {
public:
    explicit Lexer(const std::string& source);
    std::vector<Token> tokenize();

private:
    std::string source_;
    size_t pos_;
    int line_;
    int column_;

    char current() const;
    char peek() const;
    void advance();
    void skipWhitespace();
    void skipLineComment();
    void skipBlockComment();
    Token makeToken(TokenType type, const std::string& value);
    Token readNumber();
    Token readIdentifierOrKeyword();
    TokenType lookupKeyword(const std::string& ident) const;
};

} // namespace cfg_engine
