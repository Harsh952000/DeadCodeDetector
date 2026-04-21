/*
 * ast.cpp — AST debug printer
 */

#include "ast.h"
#include <iostream>

template<typename... Ts>
struct overloaded : Ts... { using Ts::operator()...; };
template<typename... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

static std::string ind(int n) { return std::string(n * 2, ' '); }

void printExpr(const Expr& expr, int i) {
    std::visit(overloaded{
        [&](const NumberExpr& e) {
            std::cout << ind(i) << "Number(" << e.value << ")\n";
        },
        [&](const VarExpr& e) {
            std::cout << ind(i) << "Var(" << e.name << ")\n";
        },
        [&](const BinaryExpr& e) {
            std::cout << ind(i) << "Binary(" << e.op << ")\n";
            printExpr(*e.left,  i+1);
            printExpr(*e.right, i+1);
        },
        [&](const UnaryExpr& e) {
            std::cout << ind(i) << "Unary(" << e.op << ")\n";
            printExpr(*e.operand, i+1);
        },
        [&](const CallExpr& e) {
            std::cout << ind(i) << "Call(" << e.callee << ")\n";
            for (auto& a : e.args) printExpr(*a, i+1);
        },
        [&](const AssignExpr& e) {
            std::cout << ind(i) << "Assign(" << e.name << ")\n";
            printExpr(*e.value, i+1);
        },
    }, expr.node);
}

void printStmt(const Stmt& stmt, int i) {
    std::visit(overloaded{
        [&](const VarDeclStmt& s) {
            std::cout << ind(i) << "VarDecl(" << s.type
                      << " " << s.name << ") L" << s.line << "\n";
            if (s.init) printExpr(*s.init, i+1);
        },
        [&](const AssignStmt& s) {
            std::cout << ind(i) << "Assign(" << s.name << ")\n";
            printExpr(*s.value, i+1);
        },
        [&](const ReturnStmt& s) {
            std::cout << ind(i) << "Return L" << s.line << "\n";
            printExpr(*s.value, i+1);
        },
        [&](const IfStmt& s) {
            std::cout << ind(i) << "If L" << s.line << "\n";
            printExpr(*s.cond, i+1);
            printStmt(*s.thenBranch, i+1);
            if (s.elseBranch) printStmt(*s.elseBranch, i+1);
        },
        [&](const WhileStmt& s) {
            std::cout << ind(i) << "While L" << s.line << "\n";
            printExpr(*s.cond, i+1);
            printStmt(*s.body, i+1);
        },
        [&](const BlockStmt& s) {
            std::cout << ind(i) << "Block\n";
            for (auto& st : s.stmts) printStmt(*st, i+1);
        },
        [&](const ExprStmt& s) {
            std::cout << ind(i) << "ExprStmt\n";
            printExpr(*s.expr, i+1);
        },
    }, stmt.node);
}

void printProgram(const Program& prog) {
    std::cout << "=== AST ===\n";
    for (auto& f : prog.functions) {
        std::cout << "Function: " << f->returnType
                  << " " << f->name << "()\n";
        for (auto& s : f->body->stmts)
            printStmt(*s, 1);
    }
    std::cout << "===========\n";
}
