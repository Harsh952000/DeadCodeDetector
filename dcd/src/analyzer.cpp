/*
 * analyzer.cpp — Dead code analysis implementation
 *
 * Three passes:
 * 1. Unused variables  — declared but never read
 * 2. Unreachable code  — code after return statement
 * 3. Dead functions    — defined but never called
 */

#include "analyzer.h"
#include <algorithm>
#include <sstream>

// ── overloaded helper for std::visit ─────────────────────────────────────────
template<typename... Ts>
struct overloaded : Ts... { using Ts::operator()...; };
template<typename... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

// ── Issue::toString ───────────────────────────────────────────────────────────
std::string Issue::toString() const {
    std::string prefix;
    switch (type) {
        case IssueType::UNUSED_VARIABLE:  prefix = "[UNUSED VAR]   "; break;
        case IssueType::UNREACHABLE_CODE: prefix = "[UNREACHABLE]  "; break;
        case IssueType::DEAD_FUNCTION:    prefix = "[DEAD FUNC]    "; break;
    }
    return prefix + "Line " + std::to_string(line) + ": " + message;
}

// ── Main entry point ──────────────────────────────────────────────────────────
std::vector<Issue> Analyzer::analyze(const Program& prog) {
    std::vector<Issue> issues;

    // Check 1 + 2: per-function checks
    for (const auto& func : prog.functions) {
        checkUnusedVariables(*func, issues);
        checkUnreachableCode(*func, issues);
    }

    // Check 3: whole-program check
    checkDeadFunctions(prog, issues);

    // Sort by line number for clean output
    std::sort(issues.begin(), issues.end(),
              [](const Issue& a, const Issue& b) {
                  return a.line < b.line;
              });

    return issues;
}

// ═══════════════════════════════════════════════════════════════════════════════
// CHECK 1 — UNUSED VARIABLES
// ═══════════════════════════════════════════════════════════════════════════════
/*
 * Algorithm:
 * Pass 1 — walk all VarDeclStmt nodes → collect {name: line}
 * Pass 2 — walk all expressions → collect {names that are read}
 * Result — declared - used = unused → WARNING
 *
 * Note: Function parameters are also tracked.
 */

void Analyzer::checkUnusedVariables(const FuncDecl& func,
                                     std::vector<Issue>& issues) {
    // declared: name → line number
    std::unordered_map<std::string, int> declared;

    // Function parameters count as declarations
    for (const auto& param : func.params)
        declared[param.name] = param.line;

    // Collect all variable declarations in function body
    collectDeclarations(*func.body, declared);

    // Collect all variable USES (reads) in the function
    std::unordered_set<std::string> used;
    for (const auto& stmt : func.body->stmts)
        collectUsedVars(*stmt, used);

    // Variables declared but never used → issue
    for (const auto& [name, line] : declared) {
        if (used.find(name) == used.end()) {
            issues.emplace_back(
                IssueType::UNUSED_VARIABLE, line,
                "Variable '" + name + "' is assigned but never used");
        }
    }
}

void Analyzer::collectDeclarations(
    const BlockStmt& block,
    std::unordered_map<std::string, int>& declared)
{
    for (const auto& stmt : block.stmts) {
        std::visit(overloaded{
            [&](const VarDeclStmt& s) {
                declared[s.name] = s.line;
            },
            [&](const IfStmt& s) {
                if (s.thenBranch) {
                    if (auto* b = std::get_if<BlockStmt>(&s.thenBranch->node))
                        collectDeclarations(*b, declared);
                }
                if (s.elseBranch) {
                    if (auto* b = std::get_if<BlockStmt>(&s.elseBranch->node))
                        collectDeclarations(*b, declared);
                }
            },
            [&](const WhileStmt& s) {
                if (auto* b = std::get_if<BlockStmt>(&s.body->node))
                    collectDeclarations(*b, declared);
            },
            [&](const BlockStmt& s) {
                collectDeclarations(s, declared);
            },
            [](const auto&) {}  // other stmts — ignore
        }, stmt->node);
    }
}

void Analyzer::collectUsedVars(const Stmt& stmt,
                                std::unordered_set<std::string>& used) {
    std::visit(overloaded{
        [&](const VarDeclStmt& s) {
            // The init expression uses variables
            if (s.init) collectUsedVarsInExpr(*s.init, used);
        },
        [&](const AssignStmt& s) {
            // Right side of assignment uses variables
            collectUsedVarsInExpr(*s.value, used);
        },
        [&](const ReturnStmt& s) {
            collectUsedVarsInExpr(*s.value, used);
        },
        [&](const IfStmt& s) {
            collectUsedVarsInExpr(*s.cond, used);
            collectUsedVars(*s.thenBranch, used);
            if (s.elseBranch) collectUsedVars(*s.elseBranch, used);
        },
        [&](const WhileStmt& s) {
            collectUsedVarsInExpr(*s.cond, used);
            collectUsedVars(*s.body, used);
        },
        [&](const BlockStmt& s) {
            for (const auto& st : s.stmts)
                collectUsedVars(*st, used);
        },
        [&](const ExprStmt& s) {
            collectUsedVarsInExpr(*s.expr, used);
        },
    }, stmt.node);
}

void Analyzer::collectUsedVarsInExpr(const Expr& expr,
                                      std::unordered_set<std::string>& used) {
    std::visit(overloaded{
        [&](const VarExpr& e) {
            // Variable is READ here → mark as used
            used.insert(e.name);
        },
        [&](const BinaryExpr& e) {
            collectUsedVarsInExpr(*e.left,  used);
            collectUsedVarsInExpr(*e.right, used);
        },
        [&](const UnaryExpr& e) {
            collectUsedVarsInExpr(*e.operand, used);
        },
        [&](const CallExpr& e) {
            for (const auto& arg : e.args)
                collectUsedVarsInExpr(*arg, used);
        },
        [&](const AssignExpr& e) {
            // x = expr — x is being written, not read
            // but the RHS expr uses variables
            collectUsedVarsInExpr(*e.value, used);
        },
        [](const NumberExpr&) {}  // constants use no variables
    }, expr.node);
}

// ═══════════════════════════════════════════════════════════════════════════════
// CHECK 2 — UNREACHABLE CODE
// ═══════════════════════════════════════════════════════════════════════════════
/*
 * Algorithm:
 * Walk each block's statement list.
 * Once a ReturnStmt is seen → all following statements are unreachable.
 *
 * int foo() {
 *     int x = 5;
 *     return x;       ← return here
 *     int y = 10;     ← unreachable! line N
 * }
 */

void Analyzer::checkUnreachableCode(const FuncDecl& func,
                                     std::vector<Issue>& issues) {
    checkBlockForUnreachable(*func.body, issues);
}

void Analyzer::checkBlockForUnreachable(const BlockStmt& block,
                                         std::vector<Issue>& issues) {
    bool returnSeen = false;

    for (const auto& stmt : block.stmts) {
        if (returnSeen) {
            // Any statement after return → unreachable
            int line = std::visit(overloaded{
                [](const VarDeclStmt& s)  { return s.line; },
                [](const AssignStmt& s)   { return s.line; },
                [](const ReturnStmt& s)   { return s.line; },
                [](const IfStmt& s)       { return s.line; },
                [](const WhileStmt& s)    { return s.line; },
                [](const BlockStmt& s)    { return s.line; },
                [](const ExprStmt& s)     { return s.line; },
            }, stmt->node);

            issues.emplace_back(
                IssueType::UNREACHABLE_CODE, line,
                "Code after 'return' statement — never executed");
        }

        // Check if this statement is a return
        if (std::holds_alternative<ReturnStmt>(stmt->node)) {
            returnSeen = true;
        }

        // Recurse into nested blocks
        std::visit(overloaded{
            [&](const IfStmt& s) {
                if (s.thenBranch) {
                    if (auto* b = std::get_if<BlockStmt>(&s.thenBranch->node))
                        checkBlockForUnreachable(*b, issues);
                }
                if (s.elseBranch) {
                    if (auto* b = std::get_if<BlockStmt>(&s.elseBranch->node))
                        checkBlockForUnreachable(*b, issues);
                }
            },
            [&](const WhileStmt& s) {
                if (auto* b = std::get_if<BlockStmt>(&s.body->node))
                    checkBlockForUnreachable(*b, issues);
            },
            [&](const BlockStmt& s) {
                checkBlockForUnreachable(s, issues);
            },
            [](const auto&) {}
        }, stmt->node);
    }
}

// ═══════════════════════════════════════════════════════════════════════════════
// CHECK 3 — DEAD FUNCTIONS
// ═══════════════════════════════════════════════════════════════════════════════
/*
 * Algorithm:
 * Pass 1 — collect all function names that are DEFINED
 * Pass 2 — walk entire AST, collect all function names that are CALLED
 * Result — defined - called = dead functions (skip "main")
 *
 * int helper() { ... }   ← defined but never called → dead
 * int main() {
 *     int x = 5;          ← no call to helper
 *     return x;
 * }
 */

void Analyzer::checkDeadFunctions(const Program& prog,
                                   std::vector<Issue>& issues) {
    // Pass 1: collect defined functions
    std::unordered_map<std::string, int> defined;
    for (const auto& func : prog.functions)
        defined[func->name] = func->line;

    // Pass 2: collect called functions
    std::unordered_set<std::string> called;
    for (const auto& func : prog.functions)
        for (const auto& stmt : func->body->stmts)
            collectCalledFunctions(*stmt, called);

    // Compare: defined - called = dead
    for (const auto& [name, line] : defined) {
        // main is always "called" by the OS — never flag it
        if (name == "main") continue;

        if (called.find(name) == called.end()) {
            issues.emplace_back(
                IssueType::DEAD_FUNCTION, line,
                "Function '" + name + "' is defined but never called");
        }
    }
}

void Analyzer::collectCalledFunctions(
    const Stmt& stmt,
    std::unordered_set<std::string>& called)
{
    std::visit(overloaded{
        [&](const VarDeclStmt& s) {
            if (s.init) collectCalledFunctionsInExpr(*s.init, called);
        },
        [&](const AssignStmt& s) {
            collectCalledFunctionsInExpr(*s.value, called);
        },
        [&](const ReturnStmt& s) {
            collectCalledFunctionsInExpr(*s.value, called);
        },
        [&](const IfStmt& s) {
            collectCalledFunctionsInExpr(*s.cond, called);
            collectCalledFunctions(*s.thenBranch, called);
            if (s.elseBranch) collectCalledFunctions(*s.elseBranch, called);
        },
        [&](const WhileStmt& s) {
            collectCalledFunctionsInExpr(*s.cond, called);
            collectCalledFunctions(*s.body, called);
        },
        [&](const BlockStmt& s) {
            for (const auto& st : s.stmts)
                collectCalledFunctions(*st, called);
        },
        [&](const ExprStmt& s) {
            collectCalledFunctionsInExpr(*s.expr, called);
        },
    }, stmt.node);
}

void Analyzer::collectCalledFunctionsInExpr(
    const Expr& expr,
    std::unordered_set<std::string>& called)
{
    std::visit(overloaded{
        [&](const CallExpr& e) {
            // This function is being called!
            called.insert(e.callee);
            // Arguments might also contain calls
            for (const auto& arg : e.args)
                collectCalledFunctionsInExpr(*arg, called);
        },
        [&](const BinaryExpr& e) {
            collectCalledFunctionsInExpr(*e.left,  called);
            collectCalledFunctionsInExpr(*e.right, called);
        },
        [&](const UnaryExpr& e) {
            collectCalledFunctionsInExpr(*e.operand, called);
        },
        [&](const AssignExpr& e) {
            collectCalledFunctionsInExpr(*e.value, called);
        },
        [](const VarExpr&)    {},
        [](const NumberExpr&) {},
    }, expr.node);
}
