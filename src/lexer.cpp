#include "cfg_engine/lexer.h"
#include <cctype>
#include <unordered_map>

namespace cfg_engine {

std::string tokenTypeToString(TokenType type) {
    static const std::unordered_map<int, std::string> names = {
        {(int)TokenType::INT, "INT"}, {(int)TokenType::FLOAT, "FLOAT"},
        {(int)TokenType::DOUBLE, "DOUBLE"}, {(int)TokenType::CHAR, "CHAR"},
        {(int)TokenType::VOID, "VOID"}, {(int)TokenType::IF, "IF"},
        {(int)TokenType::ELSE, "ELSE"}, {(int)TokenType::WHILE, "WHILE"},
        {(int)TokenType::FOR, "FOR"}, {(int)TokenType::RETURN, "RETURN"},
        {(int)TokenType::NUMBER, "NUMBER"}, {(int)TokenType::IDENTIFIER, "IDENTIFIER"},
        {(int)TokenType::PLUS, "PLUS"}, {(int)TokenType::MINUS, "MINUS"},
        {(int)TokenType::STAR, "STAR"}, {(int)TokenType::SLASH, "SLASH"},
        {(int)TokenType::PERCENT, "PERCENT"}, {(int)TokenType::ASSIGN, "ASSIGN"},
        {(int)TokenType::EQ, "EQ"}, {(int)TokenType::NEQ, "NEQ"},
        {(int)TokenType::LT, "LT"}, {(int)TokenType::GT, "GT"},
        {(int)TokenType::LE, "LE"}, {(int)TokenType::GE, "GE"},
        {(int)TokenType::AND, "AND"}, {(int)TokenType::OR, "OR"},
        {(int)TokenType::NOT, "NOT"}, {(int)TokenType::LPAREN, "LPAREN"},
        {(int)TokenType::RPAREN, "RPAREN"}, {(int)TokenType::LBRACE, "LBRACE"},
        {(int)TokenType::RBRACE, "RBRACE"}, {(int)TokenType::SEMICOLON, "SEMICOLON"},
        {(int)TokenType::COMMA, "COMMA"}, {(int)TokenType::END_OF_FILE, "EOF"},
        {(int)TokenType::UNKNOWN, "UNKNOWN"}
    };
    auto it = names.find((int)type);
    return it != names.end() ? it->second : "UNKNOWN";
}

Lexer::Lexer(const std::string& source) : source_(source), pos_(0), line_(1), column_(1) {}

char Lexer::current() const {
    return pos_ < source_.size() ? source_[pos_] : '\0';
}

char Lexer::peek() const {
    return (pos_ + 1) < source_.size() ? source_[pos_ + 1] : '\0';
}

void Lexer::advance() {
    if (current() == '\n') { line_++; column_ = 1; }
    else { column_++; }
    pos_++;
}

void Lexer::skipWhitespace() {
    while (pos_ < source_.size() && std::isspace(current())) advance();
}

void Lexer::skipLineComment() {
    while (pos_ < source_.size() && current() != '\n') advance();
}

void Lexer::skipBlockComment() {
    advance(); advance(); // skip /*
    while (pos_ < source_.size()) {
        if (current() == '*' && peek() == '/') {
            advance(); advance();
            return;
        }
        advance();
    }
}

Token Lexer::makeToken(TokenType type, const std::string& value) {
    return Token{type, value, line_, column_};
}

Token Lexer::readNumber() {
    std::string num;
    int startCol = column_;
    while (pos_ < source_.size() && std::isdigit(current())) {
        num += current();
        advance();
    }
    return Token{TokenType::NUMBER, num, line_, startCol};
}

TokenType Lexer::lookupKeyword(const std::string& ident) const {
    static const std::unordered_map<std::string, TokenType> keywords = {
        {"int", TokenType::INT}, {"float", TokenType::FLOAT},
        {"double", TokenType::DOUBLE}, {"char", TokenType::CHAR},
        {"void", TokenType::VOID}, {"if", TokenType::IF},
        {"else", TokenType::ELSE}, {"while", TokenType::WHILE},
        {"for", TokenType::FOR}, {"return", TokenType::RETURN}
    };
    auto it = keywords.find(ident);
    return it != keywords.end() ? it->second : TokenType::IDENTIFIER;
}

Token Lexer::readIdentifierOrKeyword() {
    std::string ident;
    int startCol = column_;
    while (pos_ < source_.size() && (std::isalnum(current()) || current() == '_')) {
        ident += current();
        advance();
    }
    TokenType type = lookupKeyword(ident);
    return Token{type, ident, line_, startCol};
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (pos_ < source_.size()) {
        skipWhitespace();
        if (pos_ >= source_.size()) break;
        char c = current();

        // Comments
        if (c == '/' && peek() == '/') { skipLineComment(); continue; }
        if (c == '/' && peek() == '*') { skipBlockComment(); continue; }

        // Numbers
        if (std::isdigit(c)) { tokens.push_back(readNumber()); continue; }

        // Identifiers and keywords
        if (std::isalpha(c) || c == '_') { tokens.push_back(readIdentifierOrKeyword()); continue; }

        // Two-character operators
        if (c == '=' && peek() == '=') { tokens.push_back(makeToken(TokenType::EQ, "==")); advance(); advance(); continue; }
        if (c == '!' && peek() == '=') { tokens.push_back(makeToken(TokenType::NEQ, "!=")); advance(); advance(); continue; }
        if (c == '<' && peek() == '=') { tokens.push_back(makeToken(TokenType::LE, "<=")); advance(); advance(); continue; }
        if (c == '>' && peek() == '=') { tokens.push_back(makeToken(TokenType::GE, ">=")); advance(); advance(); continue; }
        if (c == '&' && peek() == '&') { tokens.push_back(makeToken(TokenType::AND, "&&")); advance(); advance(); continue; }
        if (c == '|' && peek() == '|') { tokens.push_back(makeToken(TokenType::OR, "||")); advance(); advance(); continue; }

        // Single-character tokens
        switch (c) {
            case '+': tokens.push_back(makeToken(TokenType::PLUS, "+")); break;
            case '-': tokens.push_back(makeToken(TokenType::MINUS, "-")); break;
            case '*': tokens.push_back(makeToken(TokenType::STAR, "*")); break;
            case '/': tokens.push_back(makeToken(TokenType::SLASH, "/")); break;
            case '%': tokens.push_back(makeToken(TokenType::PERCENT, "%")); break;
            case '=': tokens.push_back(makeToken(TokenType::ASSIGN, "=")); break;
            case '<': tokens.push_back(makeToken(TokenType::LT, "<")); break;
            case '>': tokens.push_back(makeToken(TokenType::GT, ">")); break;
            case '!': tokens.push_back(makeToken(TokenType::NOT, "!")); break;
            case '(': tokens.push_back(makeToken(TokenType::LPAREN, "(")); break;
            case ')': tokens.push_back(makeToken(TokenType::RPAREN, ")")); break;
            case '{': tokens.push_back(makeToken(TokenType::LBRACE, "{")); break;
            case '}': tokens.push_back(makeToken(TokenType::RBRACE, "}")); break;
            case ';': tokens.push_back(makeToken(TokenType::SEMICOLON, ";")); break;
            case ',': tokens.push_back(makeToken(TokenType::COMMA, ",")); break;
            default:  tokens.push_back(makeToken(TokenType::UNKNOWN, std::string(1, c))); break;
        }
        advance();
    }
    tokens.push_back(Token{TokenType::END_OF_FILE, "", line_, column_});
    return tokens;
}

} // namespace cfg_engine
