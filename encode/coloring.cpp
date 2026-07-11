// ============================================================================
// coloring.cpp - Encode GRAPH COLORING into CNF. COMPLETE.
// ============================================================================
//
// THIS FILE ANSWERS THE QUESTION: "where do the boolean variables come from
// when the problem is about a graph?"
//
// PROBLEM: given a graph G, assign one of k colors to every vertex so that no
//          two ADJACENT vertices share a color.
//
// ---------------------------------------------------------------------------
// STEP 1: CREATE THE BOOLEAN VARIABLES
// ---------------------------------------------------------------------------
// There is no variable "the color of vertex v". Instead, for each (vertex, color)
// PAIR we create one true/false variable:
//
//     x[v][c] = TRUE   <=>   "vertex v is painted color c"
//
// A graph with 5 vertices and 3 colors gives 5 * 3 = 15 boolean variables.
//
// ---------------------------------------------------------------------------
// STEP 2: TRANSLATE THE RULES INTO LOGICAL CONSTRAINTS
// ---------------------------------------------------------------------------
// RULE 1 - every vertex gets AT LEAST one color:
//     for each vertex v:   (x[v][0] OR x[v][1] OR ... OR x[v][k-1])
//
// RULE 2 - every vertex gets AT MOST one color:
//     for each vertex v, each color pair c1 < c2:   (NOT x[v][c1] OR NOT x[v][c2])
//     i.e. "v cannot be both color c1 and color c2"
//
// RULE 3 - adjacent vertices differ:
//     for each edge (u,v), each color c:   (NOT x[u][c] OR NOT x[v][c])
//     i.e. "u and v cannot both be color c"
//
// ---------------------------------------------------------------------------
// STEP 3: SOLVE, THEN DECODE
// ---------------------------------------------------------------------------
// The solver only ever sees booleans. It knows NOTHING about graphs or colors.
// If it returns SAT, we read off which variables are TRUE and translate back
// into a coloring. If UNSAT, the graph simply cannot be k-colored.
//
// ---------------------------------------------------------------------------
// INPUT FORMAT (graph file):
//     <num_vertices> <num_edges>
//     <u> <v>          <- one edge per line, vertices numbered from 0
//     ...
//
// Example (a triangle - needs 3 colors, cannot be done with 2):
//     3 3
//     0 1
//     1 2
//     0 2
//
// USAGE:
//     ./encode-coloring --colors 3 graph.txt > out.cnf
//     ./minicdcl out.cnf

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>

int main(int argc, char** argv) {
    int k = 3;                    // number of colors (default 3)
    std::string graph_file;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--colors" && i + 1 < argc) {
            k = std::stoi(argv[++i]);
        } else {
            graph_file = a;
        }
    }
    if (graph_file.empty()) {
        std::cerr << "usage: " << argv[0] << " --colors <k> <graph.txt>\n";
        return 1;
    }

    std::ifstream f(graph_file);
    if (!f) {
        std::cerr << "error: cannot open " << graph_file << "\n";
        return 1;
    }

    int n, m;
    f >> n >> m;
    std::vector<std::pair<int, int>> edges;
    for (int i = 0; i < m; ++i) {
        int u, v;
        f >> u >> v;
        edges.emplace_back(u, v);
    }

    // ------------------------------------------------------------------------
    // Map (vertex, color) -> DIMACS variable number (which is 1-based):
    //
    //     var(v, c) = v * k + c + 1
    //
    // With k = 3:  vertex 0 -> vars 1,2,3    vertex 1 -> vars 4,5,6   ...
    // ------------------------------------------------------------------------
    auto var = [k](int v, int c) { return v * k + c + 1; };

    std::vector<std::string> clauses;

    // RULE 1: at least one color per vertex
    for (int v = 0; v < n; ++v) {
        std::ostringstream cl;
        for (int c = 0; c < k; ++c) cl << var(v, c) << " ";
        cl << "0";
        clauses.push_back(cl.str());
    }

    // RULE 2: at most one color per vertex
    for (int v = 0; v < n; ++v) {
        for (int c1 = 0; c1 < k; ++c1) {
            for (int c2 = c1 + 1; c2 < k; ++c2) {
                std::ostringstream cl;
                cl << -var(v, c1) << " " << -var(v, c2) << " 0";
                clauses.push_back(cl.str());
            }
        }
    }

    // RULE 3: adjacent vertices cannot share a color
    for (auto [u, v] : edges) {
        for (int c = 0; c < k; ++c) {
            std::ostringstream cl;
            cl << -var(u, c) << " " << -var(v, c) << " 0";
            clauses.push_back(cl.str());
        }
    }

    // Emit the CNF
    std::cout << "c graph coloring: " << n << " vertices, "
              << m << " edges, " << k << " colors\n";
    std::cout << "c variable x[v][c] (v=vertex, c=color) -> number v*" << k << "+c+1\n";
    std::cout << "p cnf " << n * k << " " << clauses.size() << "\n";
    for (const auto& cl : clauses) std::cout << cl << "\n";

    return 0;
}
