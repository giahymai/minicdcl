// ============================================================================
// main.cpp - Command-line entry point. COMPLETE.
// ============================================================================
//
// Usage: ./minicdcl input.cnf        (or "-" to read from stdin)
//
// Output follows the SAT competition convention:
//   s SATISFIABLE
//   v 1 -2 3 0
// or
//   s UNSATISFIABLE

#include "minicdcl/solver.hpp"
#include "minicdcl/dimacs.hpp"
#include <iostream>
#include <chrono>

using namespace minicdcl;

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: " << argv[0] << " <file.cnf | ->\n";
        return 1;
    }

    Solver solver;
    if (!parseDimacsFile(argv[1], solver)) return 1;

    auto t0 = std::chrono::steady_clock::now();
    Result r = solver.solve();
    auto t1 = std::chrono::steady_clock::now();
    double secs = std::chrono::duration<double>(t1 - t0).count();

    // Statistics go to stderr so they don't pollute the standard output format.
    std::cerr << "c variables:    " << solver.numVars()          << "\n"
              << "c clauses:      " << solver.numClauses()       << "\n"
              << "c decisions:    " << solver.stats.decisions    << "\n"
              << "c propagations: " << solver.stats.propagations << "\n"
              << "c conflicts:    " << solver.stats.conflicts    << "\n"
              << "c learnts:      " << solver.stats.learnts      << "\n"
              << "c time:         " << secs << " s\n";

    if (r == Result::Sat) {
        std::cout << "s SATISFIABLE\nv";
        const auto& m = solver.model();
        for (int v = 0; v < solver.numVars(); ++v) {
            std::cout << " " << (m[v] == LBool::True ? (v + 1) : -(v + 1));
        }
        std::cout << " 0\n";
        return 10;   // standard SAT exit code
    } else if (r == Result::Unsat) {
        std::cout << "s UNSATISFIABLE\n";
        return 20;   // standard UNSAT exit code
    }
    std::cout << "s UNKNOWN\n";
    return 0;
}
