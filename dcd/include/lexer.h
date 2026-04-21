#pragma once
/*
 * lexer.h — Tokenizer for Dead Code Detector
 *
 * Breaks source code string into meaningful tokens.
 * "int x = 10 + 5;" →
 * [KW_INT][IDENT:x][ASSIGN][NUMBER:10][PLUS][NUMBER:5][SEMI]
 */

#include <string>
#include <vector>
#include <stdexcept>
#include <unordered_map>

// ── Token Types ───────────────────────────────────────────────────────────────
enum class TokenType {
    NUMBER,     // 42
    IDENT,      // x, myVar, foo
    KW_INT,     // int
    KW_VOID,    // void
    KW_RETURN,  // return
    KW_IF,      // if
    KW_ELSE,    // else
    KW_WHILE,   // while
    PLUS,       // +
    MINUS,      // -
    STAR,       // *
    SLASH,      // /
    ASSIGN,     // =
    EQ,         // ==
    NEQ,        // !=
    LT,         // <
    GT,         // >
    LE,         // <=
    GE,         // >=
    AND,        // &&
    OR,         // ||
    NOT,        // !
    LPAREN,     // (
    RPAREN,     // )
    LBRACE,     // {
    RBRACE,     // }
    SEMI,       // ;
    COMMA,      // ,
    END,        // end of input
};

std::string tokenTypeToString(TokenType t);

// ── Token ─────────────────────────────────────────────────────────────────────
struct Token {
    TokenType   type;
    std::string value;
    int         line;
    int         col;

    Token(TokenType t, std::string v, int l, int c)
        : type(t), value(std::move(v)), line(l), col(c) {}

    std::string toString() const;
};

// ── Lexer ─────────────────────────────────────────────────────────────────────
class Lexer {
public:
    explicit Lexer(std::string source);
    std::vector<Token> tokenize();

private:
    std::string source_;
    size_t      pos_  = 0;
    int         line_ = 1;
    int         col_  = 1;

    char  current()            const;
    char  peek(int offset = 1) const;
    void  advance();
    void  skipWhitespaceAndComments();
    Token readNumber();
    Token readIdentOrKeyword();
    Token readOperatorOrDelimiter();
    Token makeToken(TokenType t, const std::string& val) const;
};
