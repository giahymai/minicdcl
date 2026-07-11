// ============================================================================
// dimacs.cpp - DIMACS CNF parser. COMPLETE - no changes needed.
// ============================================================================
//
// DIMACS FORMAT:
//
//   c this is a comment line
//   p cnf 4 2          <- 4 variables, 2 clauses
//   1 -3 4 0           <- clause (x1 OR NOT x3 OR x4), terminated by 0
//   -1 2 0             <- clause (NOT x1 OR x2)
//
// Note: DIMACS numbers variables from 1; our solver numbers them from 0.
//       So we subtract 1 when converting.

#include "minicdcl/dimacs.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib>

namespace minicdcl {

bool parseDimacs(std::istream& in, Solver& solver) {
    std::string line;
    int  num_vars    = 0;
    bool header_seen = false;

    while (std::getline(in, line)) {
        if (line.empty())  continue;
        if (line[0] == 'c') continue;              // comment

        if (line[0] == 'p') {                      // header line
            std::istringstream iss(line);
            std::string p, cnf;
            int num_clauses;
            iss >> p >> cnf >> num_vars >> num_clauses;
            if (cnf != "cnf") {
                std::cerr << "error: not a cnf file\n";
                return false;
            }
            for (int i = 0; i < num_vars; ++i) solver.newVar();
            header_seen = true;
            continue;
        }

        if (!header_seen) {
            std::cerr << "error: missing 'p cnf ...' header\n";
            return false;
        }

        std::istringstream iss(line);
        std::vector<Lit> lits;
        int x;
        while (iss >> x) {
            if (x == 0) break;                     // end of clause
            int v = std::abs(x) - 1;               // DIMACS is 1-based, we are 0-based
            if (v >= solver.numVars()) {
                std::cerr << "error: variable " << std::abs(x)
                          << " exceeds the declared count\n";
                return false;
            }
            lits.push_back(mkLit(v, /*sign=*/ x < 0));
        }
        if (!lits.empty()) {
            if (!solver.addClause(std::move(lits))) {
                return true;   // UNSAT detected while adding; parsing still succeeded
            }
        }
    }
    return true;
}

bool parseDimacsFile(const std::string& path, Solver& solver) {
    if (path == "-") {
        return parseDimacs(std::cin, solver);
    }
    std::ifstream f(path);
    if (!f) {
        std::cerr << "error: cannot open " << path << "\n";
        return false;
    }
    return parseDimacs(f, solver);
}

} // namespace minicdcl
