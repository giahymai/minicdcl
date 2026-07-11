// ============================================================================
// solver.cpp - CDCL solver implementation
// ============================================================================
//
// STATUS:
//   [S1] WEEK 1 - ALREADY WRITTEN AND WORKING. Read it, run it, understand it
//                 before moving on.
//   [S2] WEEK 2 - TODO: you write this (conflict analysis)
//   [S3] WEEK 3 - TODO: you write this (watched literals, VSIDS)
//   [S4] WEEK 4 - TODO: you write this (restarts, reduceDB)

#include "minicdcl/solver.hpp"
#include <algorithm>
#include <cmath>

namespace minicdcl {

// ============================================================================
// Public API
// ============================================================================

Var Solver::newVar() {
    Var v = static_cast<Var>(assigns_.size());
    assigns_.push_back(LBool::Undef);
    reason_.push_back(nullptr);
    level_.push_back(0);
    activity_.push_back(0.0);   // [S3] used by VSIDS
    watches_.emplace_back();    // [S3] watch list for literal 2v
    watches_.emplace_back();    // [S3] watch list for literal 2v+1
    return v;
}

bool Solver::addClause(std::vector<Lit> lits) {
    // Normalize: sort, drop duplicates, detect tautologies.
    std::sort(lits.begin(), lits.end());
    lits.erase(std::unique(lits.begin(), lits.end()), lits.end());
    for (size_t i = 0; i + 1 < lits.size(); ++i) {
        if (lits[i] == neg(lits[i + 1])) return true;  // contains x and NOT x: always true
    }

    if (lits.empty()) { ok_ = false; return false; }   // empty clause -> UNSAT

    if (lits.size() == 1) {
        // A unit clause at the root level: just assign it, no decision needed.
        if (value(lits[0]) == LBool::False) { ok_ = false; return false; }
        if (value(lits[0]) == LBool::Undef) uncheckedEnqueue(lits[0], nullptr);
        return true;
    }

    clauses_.emplace_back(std::move(lits), /*learnt=*/false);
    // [S3] When you add watched literals: call attachClause(&clauses_.back()) here.
    return true;
}

// ============================================================================
// [S1] STAGE 1 - basic DPLL. THIS SECTION IS COMPLETE.
// ============================================================================

void Solver::uncheckedEnqueue(Lit p, Clause* from) {
    // Assign p = TRUE, and record: the value, the reason, the decision level.
    assigns_[var(p)] = sign(p) ? LBool::False : LBool::True;
    reason_[var(p)]  = from;
    level_[var(p)]   = decisionLevel();
    trail_.push_back(p);
}

Clause* Solver::propagate() {
    // ------------------------------------------------------------------------
    // [S1] NAIVE VERSION: scan all clauses, repeat until nothing changes.
    //
    // For each clause, count:
    //   - any literal TRUE?    -> clause is satisfied, skip it
    //   - how many are Undef?
    //       0 and none TRUE    -> CONFLICT (return this clause)
    //       1 and none TRUE    -> UNIT: that literal is FORCED to TRUE
    //
    // This is slow (rescans everything) but it is CORRECT.
    // [S3] You will replace this entire function with two-watched-literals.
    // ------------------------------------------------------------------------
    bool changed = true;
    while (changed) {
        changed = false;

        for (Clause& c : clauses_) {
            Lit  unassigned = LIT_UNDEF;
            int  num_undef  = 0;
            bool satisfied  = false;

            for (Lit p : c.lits) {
                LBool v = value(p);
                if (v == LBool::True)  { satisfied = true; break; }
                if (v == LBool::Undef) { ++num_undef; unassigned = p; }
            }

            if (satisfied) continue;

            if (num_undef == 0) {
                return &c;                  // CONFLICT: every literal is FALSE
            }
            if (num_undef == 1) {
                uncheckedEnqueue(unassigned, &c);   // UNIT: forced assignment
                ++stats.propagations;
                changed = true;             // new assignment -> rescan
            }
        }
        // [S2] Once learnts_ exists, this loop must scan learnts_ as well.
    }
    return nullptr;   // no conflict
}

Lit Solver::pickBranchLit() {
    // [S1] Naive: first unassigned variable, always guess TRUE.
    // [S3] Replace with VSIDS: pick the variable with the highest activity_.
    for (Var v = 0; v < numVars(); ++v) {
        if (assigns_[v] == LBool::Undef) {
            return mkLit(v, /*sign=*/false);   // guess v = TRUE
        }
    }
    return LIT_UNDEF;   // everything is assigned
}

void Solver::cancelUntil(int level) {
    if (decisionLevel() <= level) return;

    int bound = trail_lim_[level];
    for (int i = static_cast<int>(trail_.size()) - 1; i >= bound; --i) {
        Var v = var(trail_[i]);
        assigns_[v] = LBool::Undef;
        reason_[v]  = nullptr;
        level_[v]   = 0;
    }
    trail_.resize(bound);
    trail_lim_.resize(level);
}

// ============================================================================
// MAIN LOOP
// ============================================================================

Result Solver::solve() {
    if (!ok_) return Result::Unsat;   // UNSAT was already detected while parsing

    while (true) {
        Clause* conflict = propagate();

        if (conflict != nullptr) {
            // ---- CONFLICT ----
            ++stats.conflicts;

            if (decisionLevel() == 0) {
                return Result::Unsat;   // conflict at root level -> unsatisfiable
            }

            // ================================================================
            // [S1] Naive chronological backtracking: undo ONE level, flip the
            //      last decision. Slow, but correct. Run it, understand it,
            //      then replace it with [S2] below.
            // ================================================================
            int lvl = decisionLevel();
            Lit last_decision = trail_[trail_lim_[lvl - 1]];
            cancelUntil(lvl - 1);
            uncheckedEnqueue(neg(last_decision), nullptr);   // try the other value

            // ----------------------------------------------------------------
            // [S2] WEEK 2: REPLACE THE BLOCK ABOVE WITH THIS:
            //
            //   std::vector<Lit> learnt;
            //   int backtrack_level;
            //   analyze(conflict, learnt, backtrack_level);
            //
            //   cancelUntil(backtrack_level);   // may skip MANY levels at once
            //
            //   if (learnt.size() == 1) {
            //       uncheckedEnqueue(learnt[0], nullptr);
            //   } else {
            //       learnts_.emplace_back(learnt, /*learnt=*/true);
            //       Clause* c = &learnts_.back();
            //       // [S3] attachClause(c);
            //       uncheckedEnqueue(learnt[0], c);   // always unit right after backjump
            //   }
            //   ++stats.learnts;
            //   // [S3] varDecayActivity();
            //
            // INVARIANT TO ASSERT: the learned clause MUST be unit immediately
            // after backjumping to backtrack_level. If it isn't, analyze() is wrong.
            // ----------------------------------------------------------------

        } else {
            // ---- NO CONFLICT: make a new decision ----

            // [S4] WEEK 4: check the restart condition here.
            //      if (stats.conflicts >= restart_limit) { cancelUntil(0); ... }
            // [S4] WEEK 4: check whether to call reduceDB().

            Lit next = pickBranchLit();
            if (next == LIT_UNDEF) {
                return Result::Sat;   // all variables assigned, no conflict -> SAT
            }

            ++stats.decisions;
            trail_lim_.push_back(static_cast<int>(trail_.size()));  // open a new level
            uncheckedEnqueue(next, nullptr);   // reason == nullptr marks a DECISION
        }
    }
}

// ============================================================================
// [S2] WEEK 2 - CONFLICT ANALYSIS   <-- THE CORE OF THE WHOLE PROJECT
// ============================================================================

void Solver::analyze(Clause* conflict,
                     std::vector<Lit>& out_learnt,
                     int& out_btlevel) {
    (void)conflict; (void)out_learnt; (void)out_btlevel;

    // ------------------------------------------------------------------------
    // TODO [S2] - the 1-UIP algorithm. Read MiniSat section 4 before writing this.
    //
    // IDEA:
    //   Walk BACKWARD along trail_, starting from the conflict clause. Replace
    //   each literal from the CURRENT decision level with its reason clause
    //   (reason_[v]) - each replacement is one RESOLUTION step. Stop as soon as
    //   exactly ONE literal from the current level remains: that is the 1-UIP.
    //
    // SKELETON:
    //
    //   std::vector<bool> seen(numVars(), false);
    //   int pathC = 0;               // literals from the current level still pending
    //   Lit p = LIT_UNDEF;
    //   Clause* c = conflict;
    //   int index = trail_.size() - 1;
    //
    //   out_learnt.clear();
    //   out_learnt.push_back(LIT_UNDEF);   // placeholder for the 1-UIP literal
    //
    //   do {
    //       for (Lit q : c->lits) {
    //           if (q == p) continue;                     // skip the resolved literal
    //           Var v = var(q);
    //           if (seen[v] || level_[v] == 0) continue;  // already handled, or root
    //
    //           seen[v] = true;
    //           // [S3] varBumpActivity(v);   <- add this in week 3
    //
    //           if (level_[v] == decisionLevel()) {
    //               ++pathC;                   // must keep resolving this one
    //           } else {
    //               out_learnt.push_back(q);   // from an older level: keep it
    //           }
    //       }
    //
    //       // Find the next 'seen' literal, walking backward down the trail
    //       while (!seen[var(trail_[index])]) --index;
    //       p = trail_[index];
    //       --index;
    //       c = reason_[var(p)];     // why p was assigned <- THIS is the implication graph
    //       seen[var(p)] = false;
    //       --pathC;
    //
    //   } while (pathC > 0);
    //
    //   out_learnt[0] = neg(p);      // p is the 1-UIP; we learn a clause containing NOT p
    //
    //   // Backtrack level = the SECOND-HIGHEST level in out_learnt
    //   if (out_learnt.size() == 1) {
    //       out_btlevel = 0;
    //   } else {
    //       size_t max_i = 1;
    //       for (size_t i = 2; i < out_learnt.size(); ++i)
    //           if (level_[var(out_learnt[i])] > level_[var(out_learnt[max_i])])
    //               max_i = i;
    //       std::swap(out_learnt[1], out_learnt[max_i]);  // position 1 matters for [S3] watches
    //       out_btlevel = level_[var(out_learnt[1])];
    //   }
    // ------------------------------------------------------------------------
}

// ============================================================================
// [S3] WEEK 3 - SPEED
// ============================================================================

void Solver::attachClause(Clause* c) {
    (void)c;
    // TODO [S3]
    // Register this clause in the watch lists of its first two literals:
    //   watches_[neg((*c)[0])].push_back(c);
    //   watches_[neg((*c)[1])].push_back(c);
    //
    // Note we watch under the OPPOSITE literal: we only care when a watched
    // literal becomes FALSE, i.e. when its negation becomes TRUE.
}

void Solver::varBumpActivity(Var v) {
    (void)v;
    // TODO [S3]
    //   activity_[v] += var_inc_;
    //   if (activity_[v] > 1e100) -> rescale ALL activities by 1e-100 (avoid overflow)
}

void Solver::varDecayActivity() {
    // TODO [S3]
    //   var_inc_ /= var_decay_;
    //
    // TRICK: instead of decaying every variable's activity (O(n)), we inflate
    // var_inc_. Same effect, O(1). This is a neat idea from MiniSat.
}

// ============================================================================
// [S4] WEEK 4 - POLISH
// ============================================================================

void Solver::reduceDB() {
    // TODO [S4]
    // Delete roughly half of the learnt clauses, preferring those with low
    // activity. CAREFUL: never delete a clause that is currently the reason_
    // of an assigned variable.
}

double Solver::luby(double y, int x) {
    // TODO [S4]
    // Luby sequence: 1, 1, 2, 1, 1, 2, 4, 1, 1, 2, 1, 1, 2, 4, 8, ...
    // Used to decide how many conflicts to allow before restarting.
    //
    //   int size, seq;
    //   for (size = 1, seq = 0; size < x + 1; ++seq, size = 2 * size + 1);
    //   while (size - 1 != x) {
    //       size = (size - 1) >> 1;
    //       --seq;
    //       x = x % size;
    //   }
    //   return std::pow(y, seq);
    (void)y; (void)x;
    return 1.0;
}

} // namespace minicdcl
