#include "mst.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

using namespace std;

vector<vector<algorithms::Edge>>
generate_undirected_graph(int n, int epv, int max_weight, unsigned seed) {
    mt19937 rng(seed);
    uniform_int_distribution<int> vd(0, n - 1);
    uniform_int_distribution<int> wd(1, max_weight);

    vector<vector<algorithms::Edge>> graph(n);
    
    // Pre-allocate (rough estimate for undirected)
    for (int i = 0; i < n; i++) {
        graph[i].reserve((size_t)epv * 2 + 2);
    }

    // Connect sequentially to ensure single connected component
    for (int i = 0; i < n - 1; i++) {
        int w = wd(rng);
        graph[i].push_back({i + 1, w});
        graph[i + 1].push_back({i, w});
    }

    // Add random undirected edges
    for (int u = 0; u < n; u++) {
        for (int j = 0; j < epv; j++) {
            int v = vd(rng);
            if (v == u) continue;
            int w = wd(rng);
            graph[u].push_back({v, w});
            graph[v].push_back({u, w}); // Ensure symmetry for MST
        }
    }

    return graph;
}

struct MSTResult {
    double time_binary_ms;
    double time_soft_ms;
    double time_std_ms;
    long long weight_exact; // true MST weight
    long long weight_soft;  // approximate MST weight
};

MSTResult run_mst_test(const vector<vector<algorithms::Edge>>& graph, double epsilon) {
    MSTResult r = {};

    // 1. Binary Heap (Exact MST)
    auto t1 = chrono::high_resolution_clock::now();
    r.weight_exact = algorithms::prim_binary_heap(graph, 0);
    auto t2 = chrono::high_resolution_clock::now();
    r.time_binary_ms = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;

    // 2. Std PQ (Exact MST, just for time comparison)
    auto t5 = chrono::high_resolution_clock::now();
    long long std_weight = algorithms::prim_standard(graph, 0);
    auto t6 = chrono::high_resolution_clock::now();
    r.time_std_ms = chrono::duration_cast<chrono::microseconds>(t6 - t5).count() / 1000.0;

    // 3. Soft Heap (Approximate MST)
    auto t3 = chrono::high_resolution_clock::now();
    r.weight_soft = algorithms::prim_soft_heap(graph, 0, epsilon);
    auto t4 = chrono::high_resolution_clock::now();
    r.time_soft_ms = chrono::duration_cast<chrono::microseconds>(t4 - t3).count() / 1000.0;

    if (r.weight_exact != std_weight) {
        cerr << "ERROR: Binary Heap and Std PQ report different MST weights!" << endl;
    }

    return r;
}

void print_header() {
    cout << left << setw(8) << "V" << setw(6) << "E/V" << setw(8) << "Eps"
         << setw(12) << "BinH(ms)" << setw(12) << "Soft(ms)" << setw(12) << "Std(ms)"
         << setw(16) << "Exact Wght" << setw(16) << "Soft Wght" << setw(12) << "Penalty(%)" << endl;
    cout << string(102, '-') << endl;
}

void print_row(int v, int epv, double eps, const MSTResult& r) {
    double penalty = 0.0;
    if (r.weight_exact > 0) {
        penalty = (100.0 * (r.weight_soft - r.weight_exact)) / r.weight_exact;
    }
    
    cout << left << setw(8) << v << setw(6) << epv << setw(8) << eps
         << fixed << setprecision(2)
         << setw(12) << r.time_binary_ms << setw(12) << r.time_soft_ms << setw(12) << r.time_std_ms
         << setw(16) << r.weight_exact << setw(16) << r.weight_soft << setw(12) << penalty << endl;
}

int main() {
    int max_weight = 100;
    unsigned seed = 42;

    cout << "======================================================================================================" << endl;
    cout << "                             SOFT HEAP MST (PRIM) BENCHMARK                                   " << endl;
    cout << "======================================================================================================" << endl;

    // --- EPSILON TRADE-OFF ---
    cout << "\n>>> IMPACTO DEL EPSILON EN EL PESO FINAL (Size = 50K V, Density = 20 E/V) <<<" << endl;
    print_header();
    vector<double> epsilons = {0.01, 0.05, 0.10, 0.30, 0.50, 0.80};
    auto g_eps = generate_undirected_graph(50000, 20, max_weight, seed);
    for (double eps : epsilons) {
        auto r = run_mst_test(g_eps, eps);
        print_row(50000, 20, eps, r);
    }
    
    // --- ESCALAMIENTO ---
    cout << "\n>>> ESCALAMIENTO DE TALLA (Epsilon = 0.1, Density = 20 E/V) <<<" << endl;
    print_header();
    vector<int> scale_vs = {10000, 50000, 100000, 250000};
    for (int v : scale_vs) {
        auto g = generate_undirected_graph(v, 20, max_weight, seed);
        auto r = run_mst_test(g, 0.1);
        print_row(v, 20, 0.1, r);
    }

    return 0;
}
