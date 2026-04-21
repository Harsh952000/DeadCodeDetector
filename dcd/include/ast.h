#pragma once
/*
 * ast.h — Abstract Syntax Tree node definitions
 *
 * Tree structure for a C-like language:
 *
 * Program
 *   └── FuncDecl: int main()
 *         └── BlockStmt
 *               ├── VarDeclStmt: int x = 10
 *               ├── VarDeclStmt: int temp = 20
 *               └── ReturnStmt: return x
 */

#include <memory>
#include <variant>
#include <vector>
#include <string>
#include <optional>

// ── Forward declarations ──────────────────────────────────────────────────────
struct NumberExpr;
struct VarExpr;
struct BinaryExpr;
struct UnaryExpr;
struct CallExpr;
struct AssignExpr;

struct VarDeclStmt;
struct AssignStmt;
struct ReturnStmt;
struct IfStmt;
struct WhileStmt;
struct BlockStmt;
struct ExprStmt;
struct FuncDecl;

// ── Expressions ───────────────────────────────────────────────────────────────

struct NumberExpr {
    int  value;
    int  line;
    explicit NumberExpr(int v, int l) : value(v), line(l) {}
};

struct VarExpr {
    std::string name;
    int         line;
    VarExpr(std::string n, int l) : name(std::move(n)), line(l) {}
};

struct BinaryExpr {
    std::string              op;
    std::unique_ptr<struct Expr> left;
    std::unique_ptr<struct Expr> right;
    int                      line;

    BinaryExpr(std::string o,
               std::unique_ptr<struct Expr> l,
               std::unique_ptr<struct Expr> r,
               int ln)
        : op(std::move(o)), left(std::move(l)),
          right(std::move(r)), line(ln) {}
};

struct UnaryExpr {
    std::string              op;
    std::unique_ptr<struct Expr> operand;
    int                      line;

    UnaryExpr(std::string o, std::unique_ptr<struct Expr> e, int l)
        : op(std::move(o)), operand(std::move(e)), line(l) {}
};

// Function call: foo(a, b)
struct CallExpr {
    std::string                           callee;   // function name
    std::vector<std::unique_ptr<struct Expr>> args;
    int                                   line;

    CallExpr(std::string c,
             std::vector<std::unique_ptr<struct Expr>> a,
             int l)
        : callee(std::move(c)), args(std::move(a)), line(l) {}
};

struct AssignExpr {
    std::string              name;
    std::unique_ptr<struct Expr> value;
    int                      line;

    AssignExpr(std::string n, std::unique_ptr<struct Expr> v, int l)
        : name(std::move(n)), value(std::move(v)), line(l) {}
};

using ExprVariant = std::variant<
    NumberExpr,
    VarExpr,
    BinaryExpr,
    UnaryExpr,
    CallExpr,
    AssignExpr
>;

struct Expr {
    ExprVariant node;
    template<typename T>
    explicit Expr(T&& n) : node(std::forward<T>(n)) {}
};

// ── Statements ────────────────────────────────────────────────────────────────

// int x = 5;  or  int x;
struct VarDeclStmt {
    std::string           type;
    std::string           name;
    std::unique_ptr<Expr> init;   // optional
    int                   line;

    VarDeclStmt(std::string t, std::string n,
                std::unique_ptr<Expr> i, int l)
        : type(std::move(t)), name(std::move(n)),
          init(std::move(i)), line(l) {}
};

// x = expr;
struct AssignStmt {
    std::string           name;
    std::unique_ptr<Expr> value;
    int                   line;

    AssignStmt(std::string n, std::unique_ptr<Expr> v, int l)
        : name(std::move(n)), value(std::move(v)), line(l) {}
};

// return expr;
struct ReturnStmt {
    std::unique_ptr<Expr> value;
    int                   line;

    ReturnStmt(std::unique_ptr<Expr> v, int l)
        : value(std::move(v)), line(l) {}
};

// if (cond) { ... } else { ... }
struct IfStmt {
    std::unique_ptr<Expr>        cond;
    std::unique_ptr<struct Stmt> thenBranch;
    std::unique_ptr<struct Stmt> elseBranch;   // optional
    int                          line;

    IfStmt(std::unique_ptr<Expr> c,
           std::unique_ptr<struct Stmt> t,
           std::unique_ptr<struct Stmt> e,
           int l)
        : cond(std::move(c)), thenBranch(std::move(t)),
          elseBranch(std::move(e)), line(l) {}
};

// while (cond) { ... }
struct WhileStmt {
    std::unique_ptr<Expr>        cond;
    std::unique_ptr<struct Stmt> body;
    int                          line;

    WhileStmt(std::unique_ptr<Expr> c,
              std::unique_ptr<struct Stmt> b,
              int l)
        : cond(std::move(c)), body(std::move(b)), line(l) {}
};

// { stmt1; stmt2; ... }
struct BlockStmt {
    std::vector<std::unique_ptr<struct Stmt>> stmts;
    int                                       line;
    explicit BlockStmt(int l) : line(l) {}
};

// expr;
struct ExprStmt {
    std::unique_ptr<Expr> expr;
    int                   line;

    ExprStmt(std::unique_ptr<Expr> e, int l)
        : expr(std::move(e)), line(l) {}
};

using StmtVariant = std::variant<
    VarDeclStmt,
    AssignStmt,
    ReturnStmt,
    IfStmt,
    WhileStmt,
    BlockStmt,
    ExprStmt
>;

struct Stmt {
    StmtVariant node;
    template<typename T>
    explicit Stmt(T&& n) : node(std::forward<T>(n)) {}
};

// ── Function declaration ──────────────────────────────────────────────────────
struct Param {
    std::string type;
    std::string name;
    int         line;
};

struct FuncDecl {
    std::string              returnType;
    std::string              name;
    std::vector<Param>       params;
    std::unique_ptr<BlockStmt> body;
    int                      line;

    FuncDecl(std::string rt, std::string n,
             std::vector<Param> p,
             std::unique_ptr<BlockStmt> b,
             int l)
        : returnType(std::move(rt)), name(std::move(n)),
          params(std::move(p)), body(std::move(b)), line(l) {}
};

// ── Program (root) ────────────────────────────────────────────────────────────
struct Program {
    std::vector<std::unique_ptr<FuncDecl>> functions;
};

// ── Printer ───────────────────────────────────────────────────────────────────
void printProgram(const Program& prog);
void printStmt(const Stmt& stmt, int indent = 0);
void printExpr(const Expr& expr, int indent = 0);
