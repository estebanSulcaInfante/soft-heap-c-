#include "soft_heap.hpp"
#include "binary_heap.hpp"
#include "dijkstra.hpp" // For Edge struct
#include <chrono>
#include <iostream>
#include <iomanip>
#include <vector>
#include <random>
#include <climits>

using namespace std;

// ============================================================
// Generador de grafo no-dirigido (idéntico al de mst_benchmark)
// ============================================================
vector<vector<algorithms::Edge>>
generate_undirected_graph(int n, int epv, int max_weight, unsigned seed) {
    mt19937 rng(seed);
    uniform_int_distribution<int> vd(0, n - 1);
    uniform_int_distribution<int> wd(1, max_weight);
    vector<vector<algorithms::Edge>> graph(n);
    for (int i = 0; i < n; i++) graph[i].reserve((size_t)epv * 2 + 2);
    for (int i = 0; i < n - 1; i++) {
        int w = wd(rng);
        graph[i].push_back({i + 1, w});
        graph[i + 1].push_back({i, w});
    }
    for (int u = 0; u < n; u++) {
        for (int j = 0; j < epv; j++) {
            int v = vd(rng);
            if (v == u) continue;
            int w = wd(rng);
            graph[u].push_back({v, w});
            graph[v].push_back({u, w});
        }
    }
    return graph;
}

// ============================================================
// Prim inline con BinaryHeap (devuelve ops)
// ============================================================
struct PrimDualResult {
    long long weight;
    double time_ms;
    unsigned long long ops;
};

PrimDualResult prim_dual_binary(const vector<vector<algorithms::Edge>>& graph, int start) {
    int n = graph.size();
    long long total_weight = 0;
    vector<bool> in_mst(n, false);
    vector<int> min_weight(n, INT_MAX);

    binary_heap::BinaryHeap bh(n);
    min_weight[start] = 0;
    bh.insert(0, start);

    auto t1 = chrono::high_resolution_clock::now();
    while (!bh.empty()) {
        auto [w, u] = bh.extract_min();
        in_mst[u] = true;
        total_weight += min_weight[u];
        for (const auto& edge : graph[u]) {
            int v = edge.to;
            int weight = edge.weight;
            if (!in_mst[v] && weight < min_weight[v]) {
                if (min_weight[v] == INT_MAX) {
                    bh.insert(weight, v);
                } else {
                    bh.decrease_key(v, weight);
                }
                min_weight[v] = weight;
            }
        }
    }
    auto t2 = chrono::high_resolution_clock::now();
    double ms = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;
    return {total_weight, ms, bh.get_op_count()};
}

PrimDualResult prim_dual_soft(const vector<vector<algorithms::Edge>>& graph, int start, double eps) {
    int n = graph.size();
    long long total_weight = 0;
    vector<bool> in_mst(n, false);
    vector<int> min_weight(n, INT_MAX);

    soft_heap::SoftHeap sh(eps);
    min_weight[start] = 0;
    sh.insert(0, start);

    auto t1 = chrono::high_resolution_clock::now();
    while (!sh.empty()) {
        Element min_elem = sh.extract_min();
        int u = min_elem.vertex;
        if (in_mst[u]) continue;
        in_mst[u] = true;
        total_weight += min_weight[u];
        for (const auto& edge : graph[u]) {
            int v = edge.to;
            int weight = edge.weight;
            if (!in_mst[v] && weight < min_weight[v]) {
                min_weight[v] = weight;
                sh.insert(weight, v);
            }
        }
    }
    auto t2 = chrono::high_resolution_clock::now();
    double ms = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;
    return {total_weight, ms, sh.get_op_count()};
}

int main() {
    cout << "=========================================================================\n";
    cout << "   DUALIDAD PRIM MST: CONTEO TEORICO vs TIEMPO REAL                   \n";
    cout << "=========================================================================\n";

#ifndef ENABLE_OP_COUNT
    cout << "\n  *** ADVERTENCIA: Compilado SIN -DENABLE_OP_COUNT ***\n";
    cout << "  *** Los conteos de operaciones seran 0.            ***\n\n";
#endif

    int max_weight = 100;
    unsigned seed = 42;
    double eps = 0.1;
    int epv = 20;

    vector<int> sizes = {10000, 50000, 100000, 250000, 500000};

    cout << "\n" << left
         << setw(10) << "V"
         << setw(14) << "BH Time(ms)"
         << setw(14) << "SH Time(ms)"
         << setw(16) << "BH Ops"
         << setw(16) << "SH Ops"
         << setw(12) << "Ops SH/BH"
         << setw(12) << "Time SH/BH"
         << setw(14) << "SH Penalty%"
         << endl;
    cout << string(108, '-') << endl;

    for (int V : sizes) {
        auto g = generate_undirected_graph(V, epv, max_weight, seed);

        auto bh = prim_dual_binary(g, 0);
        auto sh = prim_dual_soft(g, 0, eps);

        double ops_ratio = (bh.ops > 0) ? (double)sh.ops / bh.ops : 0;
        double time_ratio = (bh.time_ms > 0) ? sh.time_ms / bh.time_ms : 0;
        double penalty = (bh.weight > 0) ? 100.0 * (sh.weight - bh.weight) / bh.weight : 0;

        cout << left
             << setw(10) << V
             << fixed << setprecision(2)
             << setw(14) << bh.time_ms
             << setw(14) << sh.time_ms
             << setw(16) << bh.ops
             << setw(16) << sh.ops
             << setw(12) << ops_ratio
             << setw(12) << time_ratio
             << setw(14) << penalty
             << endl;
    }

    cout << "\n=========================================================================\n";
    cout << "  Dualidad Prim MST finalizada.\n";
    cout << "=========================================================================\n";

    return 0;
}
