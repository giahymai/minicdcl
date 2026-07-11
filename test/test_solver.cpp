// ============================================================================
// test_solver.cpp - Correctness tests. Run with: ctest --test-dir build
// ============================================================================
//
// RUN THESE AFTER EVERY CHANGE.
//
// [S2] Week 2: after you write analyze(), ALL of these must still pass.
// [S3] Week 3: after you replace propagate() with watched literals, same.
// If a test suddenly fails after an "optimization", you broke the logic.
// That is exactly why these exist.

#include "minicdcl/solver.hpp"
#include "minicdcl/dimacs.hpp"
#include <iostream>
#include <sstream>
#include <string>

using namespace minicdcl;

static int failures = 0;

static void check(bool cond, const std::string& name) {
    if (cond) {
        std::cout << "[ OK ] " << name << "\n";
    } else {
        std::cout << "[FAIL] " << name << "\n";
        ++failures;
    }
}

static Result solveString(const std::string& cnf) {
    Solver s;
    std::istringstream in(cnf);
    parseDimacs(in, s);
    return s.solve();
}

int main() {
    // (x1) -> SAT
    check(solveString("p cnf 1 1\n1 0\n") == Result::Sat,
          "unit clause -> SAT");

    // (x1) AND (NOT x1) -> UNSAT
    check(solveString("p cnf 1 2\n1 0\n-1 0\n") == Result::Unsat,
          "x AND NOT x -> UNSAT");

    // (x1 OR x2) AND (NOT x1 OR x2) -> SAT
    check(solveString("p cnf 2 2\n1 2 0\n-1 2 0\n") == Result::Sat,
          "two clauses -> SAT");

    // every combination of two variables forbidden -> UNSAT
    check(solveString("p cnf 2 4\n1 2 0\n1 -2 0\n-1 2 0\n-1 -2 0\n") == Result::Unsat,
          "all combinations forbidden -> UNSAT");

    // Propagation chain: (x1) AND (NOT x1 OR x2) AND (NOT x2 OR x3)
    // Unit propagation must force x1=T -> x2=T -> x3=T
    {
        Solver s;
        std::istringstream in("p cnf 3 3\n1 0\n-1 2 0\n-2 3 0\n");
        parseDimacs(in, s);
        check(s.solve() == Result::Sat, "propagation chain -> SAT");
        check(s.model()[2] == LBool::True, "propagation forces x3 = TRUE");
    }

    // Pigeonhole: 3 pigeons, 2 holes -> UNSAT.
    // p[i][j] = "pigeon i in hole j";  var(i,j) = i*2 + j + 1
    // A classic SAT solver test: easy to state, genuinely unsatisfiable.
    {
        std::ostringstream cnf;
        cnf << "p cnf 6 9\n";
        for (int i = 0; i < 3; ++i)                    // each pigeon in >= 1 hole
            cnf << (i * 2 + 1) << " " << (i * 2 + 2) << " 0\n";
        for (int j = 0; j < 2; ++j)                    // no two pigeons share a hole
            for (int i1 = 0; i1 < 3; ++i1)
                for (int i2 = i1 + 1; i2 < 3; ++i2)
                    cnf << -(i1 * 2 + j + 1) << " " << -(i2 * 2 + j + 1) << " 0\n";
        check(solveString(cnf.str()) == Result::Unsat,
              "pigeonhole 3 pigeons / 2 holes -> UNSAT");
    }

    // A triangle cannot be 2-colored (it needs 3 colors).
    // x[v][c], v in {0,1,2}, c in {0,1};  var(v,c) = v*2 + c + 1
    {
        std::ostringstream cnf;
        cnf << "p cnf 6 9\n";
        for (int v = 0; v < 3; ++v)                    // at least one color per vertex
            cnf << (v * 2 + 1) << " " << (v * 2 + 2) << " 0\n";
        int edges[3][2] = {{0, 1}, {1, 2}, {0, 2}};
        for (auto& e : edges)                          // adjacent vertices differ
            for (int c = 0; c < 2; ++c)
                cnf << -(e[0] * 2 + c + 1) << " " << -(e[1] * 2 + c + 1) << " 0\n";
        check(solveString(cnf.str()) == Result::Unsat,
              "triangle with 2 colors -> UNSAT");
    }

    std::cout << "\n";
    if (failures == 0) {
        std::cout << "All tests passed.\n";
        return 0;
    }
    std::cout << failures << " test(s) FAILED.\n";
    return 1;
}
