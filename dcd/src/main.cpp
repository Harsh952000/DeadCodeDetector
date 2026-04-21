/*
 * main.cpp — Dead Code Detector entry point
 *
 * Pipeline:
 *   source file → Lexer → Parser → Analyzer → Report
 */

#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "analyzer.h"

#include <iostream>
#include <fstream>
#include <string>

static std::string readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Cannot open: " + path);
    return std::string(std::istreambuf_iterator<char>(f), {});
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: dcd <source.c>\n";
        return 1;
    }

    std::string path = argv[1];

    try {
        // ── Phase 1: Read source ───────────────────────────────────────────
        std::string source = readFile(path);

        // ── Phase 2: Lex ───────────────────────────────────────────────────
        Lexer lexer(source);
        auto tokens = lexer.tokenize();

        // ── Phase 3: Parse ─────────────────────────────────────────────────
        Parser parser(std::move(tokens));
        Program ast = parser.parse();

        // ── Phase 4: Analyze ───────────────────────────────────────────────
        Analyzer analyzer;
        auto issues = analyzer.analyze(ast);

        // ── Phase 5: Report ────────────────────────────────────────────────
        std::cout << "\n";
        std::cout << "╔══════════════════════════════════════════════╗\n";
        std::cout << "║        Dead Code Detector — Report           ║\n";
        std::cout << "╚══════════════════════════════════════════════╝\n";
        std::cout << "File: " << path << "\n\n";

        if (issues.empty()) {
            std::cout << "✅  No dead code found!\n";
        } else {
            for (const auto& issue : issues)
                std::cout << "⚠   " << issue.toString() << "\n";

            std::cout << "\n── Summary ──────────────────────────────────\n";

            int unusedVars   = 0;
            int unreachable  = 0;
            int deadFuncs    = 0;

            for (const auto& i : issues) {
                if (i.type == IssueType::UNUSED_VARIABLE)  ++unusedVars;
                if (i.type == IssueType::UNREACHABLE_CODE) ++unreachable;
                if (i.type == IssueType::DEAD_FUNCTION)    ++deadFuncs;
            }

            if (unusedVars)  std::cout << "  Unused variables  : " << unusedVars  << "\n";
            if (unreachable) std::cout << "  Unreachable code  : " << unreachable  << "\n";
            if (deadFuncs)   std::cout << "  Dead functions    : " << deadFuncs   << "\n";
            std::cout << "  Total issues      : " << issues.size()  << "\n";
        }

        std::cout << "\n";
        return issues.empty() ? 0 : 1;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 2;
    }
}
