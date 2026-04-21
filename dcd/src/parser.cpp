/*
 * parser.cpp — Recursive descent parser implementation
 */

#include "parser.h"
#include <stdexcept>
#include <sstream>

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

// ── Token navigation ──────────────────────────────────────────────────────────

const Token& Parser::current() const { return tokens_[pos_]; }

const Token& Parser::peek(int offset) const {
    size_t p = pos_ + offset;
    return p < tokens_.size() ? tokens_[p] : tokens_.back();
}

const Token& Parser::consume() {
    const Token& t = tokens_[pos_];
    if (pos_ + 1 < tokens_.size()) ++pos_;
    return t;
}

const Token& Parser::expect(TokenType t, const std::string& msg) {
    if (!check(t)) error(msg + " (got '" + current().value + "')");
    return consume();
}

bool Parser::check(TokenType t) const { return current().type == t; }

bool Parser::match(TokenType t) {
    if (check(t)) { consume(); return true; }
    return false;
}

void Parser::error(const std::string& msg) const {
    throw std::runtime_error(
        "Parse error at line " + std::to_string(current().line) +
        ": " + msg);
}

// ── Type name ─────────────────────────────────────────────────────────────────
std::string Parser::parseTypeName() {
    if (check(TokenType::KW_INT))  { consume(); return "int";  }
    if (check(TokenType::KW_VOID)) { consume(); return "void"; }
    error("expected type name (int/void)");
}

// ── Program ───────────────────────────────────────────────────────────────────
Program Parser::parse() {
    Program prog;
    while (!check(TokenType::END)) {
        prog.functions.push_back(parseFuncDecl());
    }
    return prog;
}

// ── Function declaration ──────────────────────────────────────────────────────
// int foo(int a, int b) { ... }
std::unique_ptr<FuncDecl> Parser::parseFuncDecl() {
    int line = current().line;
    std::string retType = parseTypeName();
    std::string name    = expect(TokenType::IDENT, "expected function name").value;
    expect(TokenType::LPAREN, "expected '(' after function name");
    auto params = parseParams();
    expect(TokenType::RPAREN, "expected ')' after parameters");
    auto body = parseBlock();
    return std::make_unique<FuncDecl>(retType, name,
                                      std::move(params),
                                      std::move(body), line);
}

std::vector<Param> Parser::parseParams() {
    std::vector<Param> params;
    if (check(TokenType::RPAREN)) return params;  // no params

    do {
        int line = current().line;
        std::string type = parseTypeName();
        std::string name = expect(TokenType::IDENT, "expected param name").value;
        params.push_back({type, name, line});
    } while (match(TokenType::COMMA));

    return params;
}

// ── Block ─────────────────────────────────────────────────────────────────────
std::unique_ptr<BlockStmt> Parser::parseBlock() {
    int line = current().line;
    expect(TokenType::LBRACE, "expected '{'");
    auto block = std::make_unique<BlockStmt>(line);
    while (!check(TokenType::RBRACE) && !check(TokenType::END)) {
        block->stmts.push_back(parseStmt());
    }
    expect(TokenType::RBRACE, "expected '}'");
    return block;
}

// ── Statements ────────────────────────────────────────────────────────────────
std::unique_ptr<Stmt> Parser::parseStmt() {
    if (check(TokenType::KW_INT) || check(TokenType::KW_VOID)) {
        std::string type = parseTypeName();
        return parseVarDecl(type);
    }
    if (check(TokenType::KW_RETURN)) return parseReturnStmt();
    if (check(TokenType::KW_IF))     return parseIfStmt();
    if (check(TokenType::KW_WHILE))  return parseWhileStmt();
    if (check(TokenType::LBRACE)) {
        auto block = parseBlock();
        return std::make_unique<Stmt>(std::move(*block));
    }
    return parseExprStmt();
}

std::unique_ptr<Stmt> Parser::parseVarDecl(const std::string& type) {
    int line = current().line;
    std::string name = expect(TokenType::IDENT, "expected variable name").value;
    std::unique_ptr<Expr> init;
    if (match(TokenType::ASSIGN)) {
        init = parseExpr();
    }
    expect(TokenType::SEMI, "expected ';'");
    return std::make_unique<Stmt>(VarDeclStmt(type, name, std::move(init), line));
}

std::unique_ptr<Stmt> Parser::parseReturnStmt() {
    int line = current().line;
    consume();  // eat 'return'
    auto val = parseExpr();
    expect(TokenType::SEMI, "expected ';' after return");
    return std::make_unique<Stmt>(ReturnStmt(std::move(val), line));
}

std::unique_ptr<Stmt> Parser::parseIfStmt() {
    int line = current().line;
    consume();  // eat 'if'
    expect(TokenType::LPAREN, "expected '('");
    auto cond = parseExpr();
    expect(TokenType::RPAREN, "expected ')'");
    auto thenBranch = parseStmt();
    std::unique_ptr<Stmt> elseBranch;
    if (check(TokenType::KW_ELSE)) {
        consume();
        elseBranch = parseStmt();
    }
    return std::make_unique<Stmt>(
        IfStmt(std::move(cond), std::move(thenBranch),
               std::move(elseBranch), line));
}

std::unique_ptr<Stmt> Parser::parseWhileStmt() {
    int line = current().line;
    consume();  // eat 'while'
    expect(TokenType::LPAREN, "expected '('");
    auto cond = parseExpr();
    expect(TokenType::RPAREN, "expected ')'");
    auto body = parseStmt();
    return std::make_unique<Stmt>(
        WhileStmt(std::move(cond), std::move(body), line));
}

std::unique_ptr<Stmt> Parser::parseExprStmt() {
    int line = current().line;
    auto expr = parseExpr();
    expect(TokenType::SEMI, "expected ';'");
    return std::make_unique<Stmt>(ExprStmt(std::move(expr), line));
}

// ── Expressions (precedence climbing) ────────────────────────────────────────

std::unique_ptr<Expr> Parser::parseExpr()    { return parseAssign(); }

std::unique_ptr<Expr> Parser::parseAssign() {
    auto left = parseOr();
    if (check(TokenType::ASSIGN)) {
        int line = current().line;
        consume();
        if (!std::holds_alternative<VarExpr>(left->node))
            throw std::runtime_error("Invalid assignment target");
        std::string name = std::get<VarExpr>(left->node).name;
        auto right = parseAssign();
        return std::make_unique<Expr>(
            AssignExpr(name, std::move(right), line));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseOr() {
    auto left = parseAnd();
    while (check(TokenType::OR)) {
        int line = current().line;
        std::string op = consume().value;
        auto right = parseAnd();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right), line));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseAnd() {
    auto left = parseEquality();
    while (check(TokenType::AND)) {
        int line = current().line;
        std::string op = consume().value;
        auto right = parseEquality();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right), line));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseEquality() {
    auto left = parseComparison();
    while (check(TokenType::EQ) || check(TokenType::NEQ)) {
        int line = current().line;
        std::string op = consume().value;
        auto right = parseComparison();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right), line));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseComparison() {
    auto left = parseTerm();
    while (check(TokenType::LT) || check(TokenType::GT) ||
           check(TokenType::LE) || check(TokenType::GE)) {
        int line = current().line;
        std::string op = consume().value;
        auto right = parseTerm();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right), line));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseTerm() {
    auto left = parseFactor();
    while (check(TokenType::PLUS) || check(TokenType::MINUS)) {
        int line = current().line;
        std::string op = consume().value;
        auto right = parseFactor();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right), line));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseFactor() {
    auto left = parseUnary();
    while (check(TokenType::STAR) || check(TokenType::SLASH)) {
        int line = current().line;
        std::string op = consume().value;
        auto right = parseUnary();
        left = std::make_unique<Expr>(
            BinaryExpr(op, std::move(left), std::move(right), line));
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseUnary() {
    if (check(TokenType::MINUS) || check(TokenType::NOT)) {
        int line = current().line;
        std::string op = consume().value;
        auto operand = parseUnary();
        return std::make_unique<Expr>(
            UnaryExpr(op, std::move(operand), line));
    }
    return parsePrimary();
}

std::unique_ptr<Expr> Parser::parsePrimary() {
    int line = current().line;

    // Number literal
    if (check(TokenType::NUMBER)) {
        int val = std::stoi(consume().value);
        return std::make_unique<Expr>(NumberExpr(val, line));
    }

    // Identifier or function call
    if (check(TokenType::IDENT)) {
        std::string name = consume().value;

        // Function call: foo(a, b)
        if (match(TokenType::LPAREN)) {
            std::vector<std::unique_ptr<Expr>> args;
            if (!check(TokenType::RPAREN)) {
                do {
                    args.push_back(parseExpr());
                } while (match(TokenType::COMMA));
            }
            expect(TokenType::RPAREN, "expected ')'");
            return std::make_unique<Expr>(
                CallExpr(name, std::move(args), line));
        }

        // Variable reference
        return std::make_unique<Expr>(VarExpr(name, line));
    }

    // Parenthesized expression
    if (match(TokenType::LPAREN)) {
        auto expr = parseExpr();
        expect(TokenType::RPAREN, "expected ')'");
        return expr;
    }

    error("expected expression, got '" + current().value + "'");
}
