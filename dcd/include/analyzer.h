#pragma once
/*
 * analyzer.h — Dead Code Analyzer
 *
 * Three checks:
 *
 * 1. UNUSED VARIABLES
 *    int temp = 20;   ← declared but never read
 *
 * 2. UNREACHABLE CODE
 *    return x;
 *    int z = 100;     ← after return — never runs
 *
 * 3. DEAD FUNCTIONS
 *    int helper() {}  ← defined but never called
 */

#include "ast.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>

// ── Issue — one warning ───────────────────────────────────────────────────────
enum class IssueType {
    UNUSED_VARIABLE,
    UNREACHABLE_CODE,
    DEAD_FUNCTION,
};

struct Issue {
    IssueType   type;
    int         line;
    std::string message;

    Issue(IssueType t, int l, std::string m)
        : type(t), line(l), message(std::move(m)) {}

    std::string toString() const;
};

// ── Analyzer ──────────────────────────────────────────────────────────────────
class Analyzer {
public:
    // Run all checks on the program
    // Returns list of issues found
    std::vector<Issue> analyze(const Program& prog);

private:
    // ── Check 1: Unused variables ─────────────────────────────────────────────
    // Pass 1: collect all declared variables with their line numbers
    // Pass 2: collect all used variables (read in expressions)
    // Compare: declared - used = unused
    void checkUnusedVariables(const FuncDecl& func,
                               std::vector<Issue>& issues);

    void collectDeclarations(const BlockStmt& block,
                              std::unordered_map<std::string,int>& declared);

    void collectUsedVars(const Stmt& stmt,
                         std::unordered_set<std::string>& used);

    void collectUsedVarsInExpr(const Expr& expr,
                                std::unordered_set<std::string>& used);

    // ── Check 2: Unreachable code ─────────────────────────────────────────────
    // After a return statement in a block — remaining statements unreachable
    void checkUnreachableCode(const FuncDecl& func,
                               std::vector<Issue>& issues);

    void checkBlockForUnreachable(const BlockStmt& block,
                                   std::vector<Issue>& issues);

    // ── Check 3: Dead functions ───────────────────────────────────────────────
    // Pass 1: collect all defined function names
    // Pass 2: collect all called function names
    // Compare: defined - called = dead (excluding main)
    void checkDeadFunctions(const Program& prog,
                             std::vector<Issue>& issues);

    void collectCalledFunctions(const Stmt& stmt,
                                 std::unordered_set<std::string>& called);

    void collectCalledFunctionsInExpr(const Expr& expr,
                                       std::unordered_set<std::string>& called);
};
