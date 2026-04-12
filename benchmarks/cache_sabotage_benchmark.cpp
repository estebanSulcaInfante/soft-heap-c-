#include "dijkstra.hpp"
#include "binary_heap.hpp"
#include "pointer_binary_heap.hpp"
#include "soft_heap.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

using namespace std;

// Generador rapido
vector<vector<algorithms::Edge>>
generate_random_graph(int n, int epv, int max_weight, unsigned seed) {
    mt19937 rng(seed);
    uniform_int_distribution<int> vd(0, n - 1);
    uniform_int_distribution<int> wd(1, max_weight);
    vector<vector<algorithms::Edge>> graph(n);
    for (int i = 0; i < n; i++) graph[i].reserve((size_t)epv + 2);
    for (int i = 0; i < n - 1; i++) {
        int w = wd(rng);
        algorithms::Edge e1; e1.to = i + 1; e1.weight = w;
        algorithms::Edge e2; e2.to = i; e2.weight = w;
        graph[i].push_back(e1);
        graph[i + 1].push_back(e2);
    }
    for (int u = 0; u < n; u++) {
        for (int j = 0; j < epv; j++) {
            int v = vd(rng);
            if (v == u) continue;
            algorithms::Edge e; e.to = v; e.weight = wd(rng);
            graph[u].push_back(e);
        }
    }
    return graph;
}

// Implementación de Dijkstra usando nuestro pointer heap
std::vector<int>
dijkstra_pointer_binary_heap(const std::vector<std::vector<algorithms::Edge>> &graph, int start) {
    int n = graph.size();
    std::vector<int> dist(n, INT_MAX);
    dist[start] = 0;

    pointer_binary_heap::PointerBinaryHeap pq(n);
    pq.insert(0, start);

    while (!pq.empty()) {
        auto min_entry = pq.extract_min();
        int d = min_entry.key;
        int u = min_entry.vertex;

        if (d > dist[u]) continue;

        for (const auto &edge : graph[u]) {
            int v = edge.to;
            int w = edge.weight;

            if (dist[u] + w < dist[v]) {
                if (dist[v] == INT_MAX) {
                    pq.insert(dist[u] + w, v);
                } else {
                    pq.decrease_key(v, dist[u] + w);
                }
                dist[v] = dist[u] + w;
            }
        }
    }
    return dist;
}

struct CacheBenchResult {
    double time_pure_binH_ms;
    double time_pointer_binH_ms;
    double time_soft_ms;
};

CacheBenchResult run_cache_sabotage_test(const vector<vector<algorithms::Edge>>& graph) {
    CacheBenchResult r = {};
    
    // 1. Array-Based Binary Heap (Cache Perfecto)
    auto t1 = chrono::high_resolution_clock::now();
    auto dist1 = algorithms::dijkstra_binary_heap(graph, 0);
    auto t2 = chrono::high_resolution_clock::now();
    r.time_pure_binH_ms = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;

    // 2. Pointer-Based Binary Heap (Cache Roto/Saboteado)
    auto t3 = chrono::high_resolution_clock::now();
    auto dist2 = dijkstra_pointer_binary_heap(graph, 0);
    auto t4 = chrono::high_resolution_clock::now();
    r.time_pointer_binH_ms = chrono::duration_cast<chrono::microseconds>(t4 - t3).count() / 1000.0;

    // 3. Soft Heap
    auto t5 = chrono::high_resolution_clock::now();
    auto dist3 = algorithms::dijkstra_with_soft_heap(graph, 0, 0.1);
    auto t6 = chrono::high_resolution_clock::now();
    r.time_soft_ms = chrono::duration_cast<chrono::microseconds>(t6 - t5).count() / 1000.0;

    return r;
}

void print_header() {
    cout << left << setw(10) << "V" << setw(6) << "E/V"
         << setw(18) << "Pure.BinH(ms)" << setw(18) << "Ptr.BinH(ms)" << setw(18) << "Soft(ms)"
         << setw(16) << "Slowdown.Multi" << endl;
    cout << string(85, '-') << endl;
}

void print_row(int v, int epv, const CacheBenchResult& r) {
    double slowdown = r.time_pointer_binH_ms / r.time_pure_binH_ms;
    
    cout << left << setw(10) << v << setw(6) << epv 
         << fixed << setprecision(2)
         << setw(18) << r.time_pure_binH_ms 
         << setw(18) << r.time_pointer_binH_ms 
         << setw(18) << r.time_soft_ms
         << "x" << setw(15) << slowdown << endl;
}

int main() {
    int max_weight = 100;
    unsigned seed = 42;

    cout << "==========================================================================================" << endl;
    cout << "                    CACHE SABOTAGE BENCHMARK (THE PHYSICS OF CPU)                         " << endl;
    cout << "==========================================================================================" << endl;

    cout << "\n>>> IMPACTO DE PUNTEROS EN TIEMPOS DE EJECUCION DE DIJKSTRA <<<" << endl;
    print_header();
    
    vector<int> vs = {50000, 100000, 250000, 500000, 1000000};
    int epv = 20;

    for (int v : vs) {
        auto g = generate_random_graph(v, epv, max_weight, seed);
        auto r = run_cache_sabotage_test(g);
        print_row(v, epv, r);
    }

    return 0;
}
