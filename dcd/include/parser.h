#pragma once
/*
 * parser.h — Recursive descent parser
 *
 * Converts flat token list into an AST tree.
 * Grammar:
 *   program    → funcDecl*
 *   funcDecl   → type IDENT '(' params ')' block
 *   params     → (type IDENT (',' type IDENT)*)?
 *   block      → '{' stmt* '}'
 *   stmt       → varDecl | assignStmt | returnStmt
 *              | ifStmt | whileStmt | exprStmt
 *   varDecl    → type IDENT ('=' expr)? ';'
 *   expr       → assign | equality | comparison
 *              | term | factor | unary | primary
 */

#include "lexer.h"
#include "ast.h"

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);
    Program parse();

private:
    std::vector<Token> tokens_;
    size_t             pos_ = 0;

    const Token& current()                              const;
    const Token& peek(int offset = 1)                  const;
    const Token& consume();
    const Token& expect(TokenType t, const std::string& msg);
    bool         check(TokenType t)                    const;
    bool         match(TokenType t);

    // Top level
    std::unique_ptr<FuncDecl> parseFuncDecl();
    std::vector<Param>        parseParams();

    // Statements
    std::unique_ptr<Stmt> parseStmt();
    std::unique_ptr<Stmt> parseVarDecl(const std::string& type);
    std::unique_ptr<Stmt> parseReturnStmt();
    std::unique_ptr<Stmt> parseIfStmt();
    std::unique_ptr<Stmt> parseWhileStmt();
    std::unique_ptr<Stmt> parseExprStmt();
    std::unique_ptr<BlockStmt> parseBlock();

    // Expressions (precedence order — low to high)
    std::unique_ptr<Expr> parseExpr();
    std::unique_ptr<Expr> parseAssign();
    std::unique_ptr<Expr> parseOr();
    std::unique_ptr<Expr> parseAnd();
    std::unique_ptr<Expr> parseEquality();
    std::unique_ptr<Expr> parseComparison();
    std::unique_ptr<Expr> parseTerm();
    std::unique_ptr<Expr> parseFactor();
    std::unique_ptr<Expr> parseUnary();
    std::unique_ptr<Expr> parsePrimary();

    std::string parseTypeName();

    [[noreturn]] void error(const std::string& msg) const;
};
