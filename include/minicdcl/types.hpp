#pragma once
// ============================================================================
// types.hpp - Core types: variables, literals, clauses
// ============================================================================
//
// TERMINOLOGY (read this before anything else):
//
//   Var     : a boolean variable, numbered 0, 1, 2, ...
//   Lit     : a "literal" = a variable OR its negation.
//             e.g. x3 is a literal, and so is NOT x3.
//   Clause  : an OR of literals.   e.g. (x1 OR NOT x3 OR x4)
//   CNF     : an AND of clauses.   This is the solver's input format.
//
// LITERAL ENCODING (important - used by every real solver):
//   We encode a literal as an integer:
//       positive literal  x_v      ->  2*v
//       negative literal  NOT x_v  ->  2*v + 1
//   This gives us:
//       variable of a literal :  lit >> 1
//       is it negated?        :  lit & 1
//       the opposite literal  :  lit ^ 1      <- a single XOR!
//   It also lets us use literals directly as array indices, which is fast.

#include <cstdint>
#include <vector>
#include <cassert>

namespace minicdcl {

using Var = int32_t;   // variable: 0, 1, 2, ...
using Lit = int32_t;   // encoded literal (see above)

constexpr Var VAR_UNDEF = -1;
constexpr Lit LIT_UNDEF = -1;

// Build a literal from a variable.
//   sign = false -> positive literal (x_v)
//   sign = true  -> negative literal (NOT x_v)
inline Lit mkLit(Var v, bool sign = false) {
    assert(v >= 0);
    return 2 * v + (sign ? 1 : 0);
}

inline Var  var(Lit p)  { return p >> 1; }   // literal -> variable
inline bool sign(Lit p) { return p & 1; }    // true if negative literal
inline Lit  neg(Lit p)  { return p ^ 1; }    // the opposite literal

// A variable's current assignment.
// int8_t rather than a plain enum: this array gets large, so size matters.
enum class LBool : int8_t {
    False = 0,
    True  = 1,
    Undef = 2   // not yet assigned
};

inline LBool negate(LBool v) {
    if (v == LBool::Undef) return LBool::Undef;
    return (v == LBool::True) ? LBool::False : LBool::True;
}

// ---------------------------------------------------------------------------
// Clause: an OR of literals.
//
// STAGE 1: a plain vector<Lit> is fine.
// STAGE 3: once you optimize, you'll want an arena allocator (all clauses
//          stored contiguously) so propagation is cache-friendly. But do NOT
//          optimize this early - make it WORK first.
// ---------------------------------------------------------------------------
struct Clause {
    std::vector<Lit> lits;
    bool   learnt   = false;  // true if the solver LEARNED this clause itself
                              // (stage 2 onward)
    double activity = 0.0;    // stage 4: used to decide which clauses to delete

    Clause() = default;
    explicit Clause(std::vector<Lit> ls, bool lrn = false)
        : lits(std::move(ls)), learnt(lrn) {}

    size_t size() const { return lits.size(); }
    Lit&   operator[](size_t i)       { return lits[i]; }
    Lit    operator[](size_t i) const { return lits[i]; }
};

enum class Result {
    Sat,
    Unsat,
    Unknown   // hit a time/budget limit
};

} // namespace minicdcl
