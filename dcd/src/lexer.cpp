/*
 * lexer.cpp — Tokenizer implementation
 */

#include "lexer.h"
#include <cctype>
#include <sstream>

static const std::unordered_map<std::string, TokenType> KEYWORDS = {
    {"int",    TokenType::KW_INT},
    {"void",   TokenType::KW_VOID},
    {"return", TokenType::KW_RETURN},
    {"if",     TokenType::KW_IF},
    {"else",   TokenType::KW_ELSE},
    {"while",  TokenType::KW_WHILE},
};

std::string tokenTypeToString(TokenType t) {
    switch (t) {
        case TokenType::NUMBER:    return "NUMBER";
        case TokenType::IDENT:     return "IDENT";
        case TokenType::KW_INT:    return "int";
        case TokenType::KW_VOID:   return "void";
        case TokenType::KW_RETURN: return "return";
        case TokenType::KW_IF:     return "if";
        case TokenType::KW_ELSE:   return "else";
        case TokenType::KW_WHILE:  return "while";
        case TokenType::PLUS:      return "+";
        case TokenType::MINUS:     return "-";
        case TokenType::STAR:      return "*";
        case TokenType::SLASH:     return "/";
        case TokenType::ASSIGN:    return "=";
        case TokenType::EQ:        return "==";
        case TokenType::NEQ:       return "!=";
        case TokenType::LT:        return "<";
        case TokenType::GT:        return ">";
        case TokenType::LE:        return "<=";
        case TokenType::GE:        return ">=";
        case TokenType::AND:       return "&&";
        case TokenType::OR:        return "||";
        case TokenType::NOT:       return "!";
        case TokenType::LPAREN:    return "(";
        case TokenType::RPAREN:    return ")";
        case TokenType::LBRACE:    return "{";
        case TokenType::RBRACE:    return "}";
        case TokenType::SEMI:      return ";";
        case TokenType::COMMA:     return ",";
        case TokenType::END:       return "END";
    }
    return "?";
}

std::string Token::toString() const {
    return "[" + tokenTypeToString(type) + " '" + value +
           "' L" + std::to_string(line) + "]";
}

Lexer::Lexer(std::string source) : source_(std::move(source)) {}

char Lexer::current() const {
    return pos_ < source_.size() ? source_[pos_] : '\0';
}

char Lexer::peek(int offset) const {
    size_t p = pos_ + offset;
    return p < source_.size() ? source_[p] : '\0';
}

void Lexer::advance() {
    if (pos_ < source_.size()) {
        if (source_[pos_] == '\n') { ++line_; col_ = 1; }
        else                        ++col_;
        ++pos_;
    }
}

void Lexer::skipWhitespaceAndComments() {
    while (pos_ < source_.size()) {
        if (std::isspace(current())) {
            advance();
        }
        // Single line comment: // ...
        else if (current() == '/' && peek() == '/') {
            while (current() != '\n' && current() != '\0') advance();
        }
        // Block comment: /* ... */
        else if (current() == '/' && peek() == '*') {
            advance(); advance();
            while (!(current() == '*' && peek() == '/') && current() != '\0')
                advance();
            if (current() != '\0') { advance(); advance(); }
        }
        else break;
    }
}

Token Lexer::makeToken(TokenType t, const std::string& val) const {
    return Token(t, val, line_, col_);
}

Token Lexer::readNumber() {
    int startLine = line_, startCol = col_;
    std::string val;
    while (std::isdigit(current())) { val += current(); advance(); }
    return Token(TokenType::NUMBER, val, startLine, startCol);
}

Token Lexer::readIdentOrKeyword() {
    int startLine = line_, startCol = col_;
    std::string val;
    while (std::isalnum(current()) || current() == '_') {
        val += current(); advance();
    }
    auto it = KEYWORDS.find(val);
    TokenType type = (it != KEYWORDS.end()) ? it->second : TokenType::IDENT;
    return Token(type, val, startLine, startCol);
}

Token Lexer::readOperatorOrDelimiter() {
    int startLine = line_, startCol = col_;
    char c = current(); advance();

    if (c == '=' && current() == '=') { advance(); return Token(TokenType::EQ,  "==", startLine, startCol); }
    if (c == '!' && current() == '=') { advance(); return Token(TokenType::NEQ, "!=", startLine, startCol); }
    if (c == '<' && current() == '=') { advance(); return Token(TokenType::LE,  "<=", startLine, startCol); }
    if (c == '>' && current() == '=') { advance(); return Token(TokenType::GE,  ">=", startLine, startCol); }
    if (c == '&' && current() == '&') { advance(); return Token(TokenType::AND, "&&", startLine, startCol); }
    if (c == '|' && current() == '|') { advance(); return Token(TokenType::OR,  "||", startLine, startCol); }

    switch (c) {
        case '+': return Token(TokenType::PLUS,   "+", startLine, startCol);
        case '-': return Token(TokenType::MINUS,  "-", startLine, startCol);
        case '*': return Token(TokenType::STAR,   "*", startLine, startCol);
        case '/': return Token(TokenType::SLASH,  "/", startLine, startCol);
        case '=': return Token(TokenType::ASSIGN, "=", startLine, startCol);
        case '<': return Token(TokenType::LT,     "<", startLine, startCol);
        case '>': return Token(TokenType::GT,     ">", startLine, startCol);
        case '!': return Token(TokenType::NOT,    "!", startLine, startCol);
        case '(': return Token(TokenType::LPAREN, "(", startLine, startCol);
        case ')': return Token(TokenType::RPAREN, ")", startLine, startCol);
        case '{': return Token(TokenType::LBRACE, "{", startLine, startCol);
        case '}': return Token(TokenType::RBRACE, "}", startLine, startCol);
        case ';': return Token(TokenType::SEMI,   ";", startLine, startCol);
        case ',': return Token(TokenType::COMMA,  ",", startLine, startCol);
        default:
            throw std::runtime_error(
                "Unknown character '" + std::string(1, c) +
                "' at line " + std::to_string(startLine));
    }
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (true) {
        skipWhitespaceAndComments();
        if (pos_ >= source_.size()) {
            tokens.emplace_back(TokenType::END, "", line_, col_);
            break;
        }
        if (std::isdigit(current()))
            tokens.push_back(readNumber());
        else if (std::isalpha(current()) || current() == '_')
            tokens.push_back(readIdentOrKeyword());
        else
            tokens.push_back(readOperatorOrDelimiter());
    }
    return tokens;
}
