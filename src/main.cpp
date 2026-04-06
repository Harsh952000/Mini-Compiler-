/*
 * main.cpp — MiniLang Compiler Driver
 *
 * Pipeline:
 *   Source → Lexer → Tokens → Parser → AST → IRGen → IR → Optimizer → IR'
 *
 * Run:   ./minicompiler <source.ml>
 * Or:    ./minicompiler  (reads from stdin)
 */

#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "codegen.h"
#include "optimizer.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

static std::string readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Cannot open file: " + path);
    return std::string(std::istreambuf_iterator<char>(f), {});
}

int main(int argc, char* argv[]) {
    std::string source;

    if (argc > 1) {
        source = readFile(argv[1]);
    } else {
        // Read from stdin
        source = std::string(std::istreambuf_iterator<char>(std::cin), {});
    }

    try {
        std::cout << "=== Source ===\n" << source << "\n\n";

        // ── Phase 1: Lexing ────────────────────────────────────────────────
        Lexer lexer(source);
        auto tokens = lexer.tokenize();

        std::cout << "=== Tokens ===\n";
        for (const auto& tok : tokens)
            std::cout << tok.toString() << "\n";
        std::cout << "\n";

        // ── Phase 2: Parsing ───────────────────────────────────────────────
        Parser parser(std::move(tokens));
        Program ast = parser.parse();
        printAST(ast);
        std::cout << "\n";

        // ── Phase 3: IR Generation ─────────────────────────────────────────
        IRGenerator gen;
        IRProgram ir = gen.generate(ast);
        std::cout << "=== IR (before optimization) ===\n";
        ir.dump();
        std::cout << "\n";

        // ── Phase 4: Optimization ──────────────────────────────────────────
        Optimizer opt;
        IRProgram optimized = opt.optimize(std::move(ir));
        std::cout << "=== IR (after optimization) ===\n";
        optimized.dump();

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
