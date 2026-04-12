#include "dijkstra.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

using namespace std;

// Genera un grafo aleatorio conexo
vector<vector<algorithms::Edge>>
generate_random_graph(int n, int edges_per_vertex, int max_weight,
                      unsigned seed) {
    mt19937 rng(seed);
    uniform_int_distribution<int> vertex_dist(0, n - 1);
    uniform_int_distribution<int> weight_dist(1, max_weight);

    vector<vector<algorithms::Edge>> graph(n);

    // Asegurar conectividad: cadena 0->1->2->...->n-1
    for (int i = 0; i < n - 1; i++) {
        int w = weight_dist(rng);
        graph[i].push_back({i + 1, w});
        graph[i + 1].push_back({i, w});
    }

    // Aristas aleatorias adicionales
    for (int u = 0; u < n; u++) {
        for (int j = 0; j < edges_per_vertex; j++) {
            int v = vertex_dist(rng);
            if (v == u)
                continue;
            int w = weight_dist(rng);
            graph[u].push_back({v, w});
        }
    }

    return graph;
}

void compare_results(const vector<int> &dist_ref,
                     const vector<int> &dist_soft, int n,
                     const string &label) {
    int mismatches = 0;
    int corrupted_worse = 0;
    int corrupted_better = 0;

    for (int i = 0; i < n; i++) {
        if (dist_ref[i] != dist_soft[i]) {
            mismatches++;
            if (dist_soft[i] > dist_ref[i])
                corrupted_worse++;
            else
                corrupted_better++;
        }
    }

    cout << "  [" << label << "] Discrepancias: " << mismatches << "/" << n
         << " (" << fixed << setprecision(2) << (100.0 * mismatches / n)
         << "%)";
    if (corrupted_better > 0) {
        cout << " !! " << corrupted_better << " errores logicos !!";
    }
    cout << endl;
}

struct BenchResult {
    double time_binary_ms;
    double time_soft_ms;
    double time_std_ms;
    int vertices;
    int edges_per_vertex;
    int mismatches;
};

BenchResult run_benchmark(int n, int epv, int max_weight, unsigned seed) {
    auto graph = generate_random_graph(n, epv, max_weight, seed);

    // Binary Heap (nuestro)
    auto t1 = chrono::high_resolution_clock::now();
    auto dist_bin = algorithms::dijkstra_binary_heap(graph, 0);
    auto t2 = chrono::high_resolution_clock::now();
    double time_bin =
        chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;

    // Soft Heap
    auto t3 = chrono::high_resolution_clock::now();
    auto dist_soft = algorithms::dijkstra_with_soft_heap(graph, 0);
    auto t4 = chrono::high_resolution_clock::now();
    double time_soft =
        chrono::duration_cast<chrono::microseconds>(t4 - t3).count() / 1000.0;

    // std::priority_queue (referencia)
    auto t5 = chrono::high_resolution_clock::now();
    auto dist_std = algorithms::dijkstra_standard(graph, 0);
    auto t6 = chrono::high_resolution_clock::now();
    double time_std =
        chrono::duration_cast<chrono::microseconds>(t6 - t5).count() / 1000.0;

    // Contar discrepancias vs binary heap (ground truth exacto)
    int mismatches = 0;
    for (int i = 0; i < n; i++) {
        if (dist_bin[i] != dist_soft[i])
            mismatches++;
    }

    return {time_bin, time_soft, time_std, n, epv, mismatches};
}

int main() {
    cout << "=============================================================="
         << endl;
    cout << "  BinaryHeap vs SoftHeap vs std::pq  -  Dijkstra Benchmark   "
         << endl;
    cout << "=============================================================="
         << endl;
    cout << endl;

    vector<pair<int, int>> configs = {
        {1000, 15},   {5000, 20},   {10000, 20},
        {10000, 50},  {50000, 20},  {50000, 50},
        {100000, 20}, {100000, 50}, {500000, 20},
    };

    int max_weight = 100;
    unsigned seed = 42;

    cout << left << setw(10) << "V" << setw(8) << "E/V" << setw(14)
         << "BinHeap(ms)" << setw(14) << "SoftH(ms)" << setw(14)
         << "std::pq(ms)" << setw(10) << "SH/BH" << setw(10) << "SH/std"
         << setw(12) << "Discrepan." << endl;
    cout << string(92, '-') << endl;

    for (auto &[n, epv] : configs) {
        auto r = run_benchmark(n, epv, max_weight, seed);

        double ratio_vs_bin = r.time_soft_ms / r.time_binary_ms;
        double ratio_vs_std = r.time_soft_ms / r.time_std_ms;

        cout << left << setw(10) << r.vertices << setw(8)
             << r.edges_per_vertex << fixed << setprecision(3) << setw(14)
             << r.time_binary_ms << setw(14) << r.time_soft_ms << setw(14)
             << r.time_std_ms << setprecision(2) << setw(10) << ratio_vs_bin
             << setw(10) << ratio_vs_std << setw(12) << r.mismatches << endl;
    }

    // Detalle de la prueba mas grande
    cout << endl;
    cout << "=============================================================="
         << endl;
    cout << "  Detalle de la prueba mas grande (100K V, 20 E/V)             "
         << endl;
    cout << "=============================================================="
         << endl;

    auto graph = generate_random_graph(100000, 20, max_weight, seed);
    auto dist_bin = algorithms::dijkstra_binary_heap(graph, 0);
    auto dist_soft = algorithms::dijkstra_with_soft_heap(graph, 0);
    auto dist_std = algorithms::dijkstra_standard(graph, 0);

    compare_results(dist_bin, dist_soft, 100000, "SoftHeap vs BinaryHeap");
    compare_results(dist_bin, dist_std, 100000, "std::pq   vs BinaryHeap");

    cout << endl;
    cout << "Tests complete." << endl;

    return 0;
}
