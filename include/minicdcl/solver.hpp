#pragma once
// ============================================================================
// solver.hpp - Architecture of the CDCL solver
// ============================================================================
//
// THIS HEADER IS THE MAP OF THE PROJECT. Every method below corresponds to a
// concept you need to learn. Methods are tagged [S1]..[S4] by the STAGE (week)
// in which you implement them.
//
// THE CDCL MAIN LOOP (understand this and you understand 80% of the project):
//
//   while (true) {
//       conflict = propagate();          // force all implied assignments
//       if (conflict) {
//           if (decisionLevel == 0) return UNSAT;   // conflict at root -> no solution
//           learnt = analyze(conflict);  // WHY did this conflict happen?
//           backjump(...);               // jump back to the level that caused it
//           addLearntClause(learnt);     // never make this class of mistake again
//       } else {
//           if (allVarsAssigned()) return SAT;
//           decide();                    // guess a value for a new variable
//       }
//   }

#include "minicdcl/types.hpp"
#include <vector>

namespace minicdcl {

class Solver {
public:
    Solver() = default;

    // --- Public API --------------------------------------------------------
    Var    newVar();                          // create a new variable
    bool   addClause(std::vector<Lit> lits);  // returns false if UNSAT is immediate
    Result solve();
    const std::vector<LBool>& model() const { return assigns_; }  // valid when SAT

    int numVars()    const { return static_cast<int>(assigns_.size()); }
    int numClauses() const { return static_cast<int>(clauses_.size()); }

    // --- Statistics (print these; they are how you measure progress) --------
    struct Stats {
        uint64_t decisions    = 0;
        uint64_t propagations = 0;
        uint64_t conflicts    = 0;
        uint64_t learnts      = 0;
        uint64_t restarts     = 0;
    };
    Stats stats;

private:
    // ========================================================================
    // SOLVER STATE
    // ========================================================================

    // false once we know the instance is UNSAT (empty clause, or contradictory
    // unit clauses in the input). solve() can then return immediately.
    bool ok_ = true;

    std::vector<Clause> clauses_;   // original clauses from the input
    std::vector<Clause> learnts_;   // clauses the solver learned itself     [S2]

    // assigns_[v] = current value of variable v (True / False / Undef)
    std::vector<LBool> assigns_;

    // trail_ = the STACK of assigned literals, in chronological order.
    // This is the central data structure: it records history so we can undo.
    std::vector<Lit> trail_;

    // trail_lim_[d] = index into trail_ where decision level d begins.
    // This is how we know how far to unwind when we backjump.
    std::vector<int> trail_lim_;

    // reason_[v] = the clause that FORCED variable v to its current value,
    //              or nullptr if v was a DECISION (we guessed it).
    //
    // NOTE: reason_ IS the implication graph, stored as an array.        [S2]
    std::vector<Clause*> reason_;

    // level_[v] = the decision level at which v was assigned
    std::vector<int> level_;

    int decisionLevel() const { return static_cast<int>(trail_lim_.size()); }

    // ========================================================================
    // [S1] STAGE 1 - WEEK 1: basic DPLL
    // ========================================================================

    // Assign literal p to TRUE. 'from' is the clause that forced it (if any).
    // Writes to trail_, assigns_, reason_, level_.
    void uncheckedEnqueue(Lit p, Clause* from = nullptr);   // [S1]

    // UNIT PROPAGATION - the heart of the solver.
    //
    // Idea: if a clause has exactly one unassigned literal and all the others
    // are FALSE, then that literal MUST be TRUE. Assign it, and repeat - the
    // new assignment may force further assignments (a chain reaction).
    //
    // Returns: the conflicting clause (all literals FALSE), or nullptr if fine.
    //
    // [S1] Naive version: scan EVERY clause on every assignment. Slow but correct.
    // [S3] Replace with TWO-WATCHED LITERALS -> orders of magnitude faster.
    Clause* propagate();                                    // [S1] -> [S3]

    // Pick an unassigned variable and guess a value for it.
    // [S1] Naive: first unassigned variable, always guess TRUE.
    // [S3] Replace with VSIDS.
    Lit pickBranchLit();                                    // [S1] -> [S3]

    // Undo every assignment made above decision level 'level'.
    void cancelUntil(int level);                            // [S1]

    // NOTE: Var and Lit are both int32_t, so value(Var) and value(Lit) would be
    // the SAME signature - the compiler rejects that overload. Hence two names.
    // (Real MiniSat avoids this by making Lit a distinct struct.)
    LBool varValue(Var v) const { return assigns_[v]; }

    LBool value(Lit p) const {
        LBool v = assigns_[var(p)];
        return sign(p) ? negate(v) : v;
    }

    // ========================================================================
    // [S2] STAGE 2 - WEEK 2: CDCL core   <-- THE HARDEST AND MOST IMPORTANT PART
    // ========================================================================

    // CONFLICT ANALYSIS.
    //
    // When propagate() returns a conflicting clause, we do NOT just undo one
    // decision. Instead we ask: "WHY did this conflict happen?"
    //
    // We walk BACKWARD through the implication graph (via reason_), starting
    // from the conflict clause, replacing each literal with the REASON it was
    // assigned - each replacement is a RESOLUTION step - until exactly ONE
    // literal from the current decision level remains. That stopping point is
    // the 1-UIP (First Unique Implication Point).
    //
    // The result is a new clause we have LEARNED: it permanently rules out an
    // entire CLASS of bad assignments, not just this one case.
    //
    // out_btlevel = the decision level to jump back to. This can skip MANY
    //               levels at once -> "non-chronological backjumping".
    void analyze(Clause* conflict,
                 std::vector<Lit>& out_learnt,
                 int& out_btlevel);                         // [S2]

    // ========================================================================
    // [S3] STAGE 3 - WEEK 3: speed
    // ========================================================================

    // TWO-WATCHED LITERALS:
    // Each clause "watches" exactly 2 of its literals. A clause can only become
    // unit when one of its watched literals is assigned FALSE.
    // => Most assignments touch no clauses at all.
    //
    // watches_[p] = the clauses currently watching literal p.
    std::vector<std::vector<Clause*>> watches_;             // [S3]
    void attachClause(Clause* c);                           // [S3]

    // VSIDS: prefer variables that appear in RECENT conflicts.
    std::vector<double> activity_;                          // [S3]
    double var_inc_   = 1.0;
    double var_decay_ = 0.95;
    void varBumpActivity(Var v);                            // [S3]
    void varDecayActivity();                                // [S3]

    // ========================================================================
    // [S4] STAGE 4 - WEEK 4: polish
    // ========================================================================

    void reduceDB();                        // drop low-value learnt clauses  [S4]
    static double luby(double y, int x);    // Luby sequence for restarts     [S4]
};

} // namespace minicdcl
