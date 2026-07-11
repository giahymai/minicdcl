# MiniCDCL

A SAT solver written from scratch in C++, plus encoders that turn other NP-hard problems into SAT.

**The solver answers one question:** given a set of logical constraints, find an assignment of true/false that satisfies all of them — or prove none exists.

That single capability is a master key. Graph coloring, Sudoku, scheduling, clique-finding — they all reduce to the same shape: "assign values subject to constraints." You build one engine, and each encoder opens up a new class of problems.

---

## Quick start

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build          # 8/8 must pass
```

Solve a CNF instance:

```bash
$ ./build/minicdcl benchmarks/sat_simple.cnf
s SATISFIABLE
v 1 -2 3 0
```

Ask whether a triangle can be 2-colored:

```bash
$ ./build/encode-coloring --colors 2 benchmarks/triangle.txt | ./build/minicdcl -
s UNSATISFIABLE          # correct: a triangle needs 3 colors
```

With 3 colors it works:

```bash
$ ./build/encode-coloring --colors 3 benchmarks/triangle.txt | ./build/minicdcl -
s SATISFIABLE
v 1 -2 -3 -4 5 -6 -7 -8 9 0
```

Reading that off: var 1 TRUE → vertex 0 gets color 0; var 5 TRUE → vertex 1 gets color 1; var 9 TRUE → vertex 2 gets color 2. Three vertices, three colors, no adjacent pair matching.

**Same solver both times.** Only the encoder in front of it changed.

---

## Project status

This skeleton **builds and runs**, but only at the basic DPLL level (Stage 1). It is correct but slow. Your job is to turn it into a real CDCL solver.

| Stage | Content | Status |
|-------|---------|--------|
| **1** | DPLL: unit propagation, backtracking | Done — read it, don't rewrite it |
| **2** | CDCL: conflict analysis (1-UIP), backjumping | TODO |
| **3** | Speed: two-watched literals, VSIDS | TODO |
| **4** | Polish: restarts, clause DB reduction, more encoders | TODO |

Every method in `solver.hpp` is tagged `[S1]`–`[S4]` so you always know which stage it belongs to. The TODO bodies in `solver.cpp` contain the algorithm skeletons.

---

## Layout

```
include/minicdcl/
  types.hpp       # Lit, Var, Clause — the integer literal-encoding trick
  solver.hpp      # the architectural map; methods tagged [S1]..[S4]
  dimacs.hpp
src/
  solver.cpp      # [S1] complete  |  [S2][S3][S4] guided TODOs
  dimacs.cpp      # CNF parser — complete
  main.cpp        # CLI — complete
encode/
  coloring.cpp    # graph coloring -> CNF (complete; read it to see how encoding works)
test/
  test_solver.cpp # 8 tests — run after every change
benchmarks/
  *.cnf, *.txt    # sample instances
scripts/
  bench.sh        # timing harness
```

Read `types.hpp` → `solver.hpp` → `solver.cpp`, in that order. Those three files are the whole idea.

---

## DIMACS CNF format

```
c lines beginning with c are comments
p cnf 3 2       <- 3 variables, 2 clauses
1 -3 0          <- clause (x1 OR NOT x3), terminated by 0
-1 2 0          <- clause (NOT x1 OR x2)
```

A positive number is a variable; a negative number is its negation; `0` ends the clause. The file as a whole is an AND of clauses.

---

## What it can realistically handle

| Problem | Scale (once Stages 2–3 are done) |
|---------|----------------------------------|
| Sudoku, N-Queens | Instant |
| Graph coloring | Hundreds to low thousands of vertices |
| Random 3-SAT (SATLIB `uf`/`uuf`) | Hundreds of variables, fast |
| Industrial hardware-verification instances | No — those need Kissat/CaDiCaL |

It solves real instances of genuinely NP-hard problems, up to a moderate size. It is not built to compete with industrial solvers representing decades of tuning.

---

## Extensions

- **DRAT proof logging** — emit a machine-checkable certificate for UNSAT results, verify with `drat-trim`.
- **DPLL(T) / lightweight SMT** — bolt on a theory solver (congruence closure for equality, simplex for linear arithmetic).
- **More encoders** — Sudoku, Hamiltonian path, scheduling.
- **Ablation study** — measure how much watched literals / VSIDS / restarts each contribute.

---

## References

- **Eén & Sörensson, _An Extensible SAT-solver_** (the MiniSat paper) — the single most important reference. A complete solver in ~600 lines.
- Marques-Silva, Lynce & Malik, _Conflict-Driven Clause Learning SAT Solvers_ (Handbook of Satisfiability)
- Biere, Heule, van Maaren & Walsh (eds.), _Handbook of Satisfiability_

---

## License

MIT
