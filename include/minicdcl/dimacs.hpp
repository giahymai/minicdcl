#pragma once
// dimacs.hpp - Read CNF files in DIMACS format

#include "minicdcl/solver.hpp"
#include <istream>
#include <string>

namespace minicdcl {

bool parseDimacs(std::istream& in, Solver& solver);
bool parseDimacsFile(const std::string& path, Solver& solver);

} // namespace minicdcl
