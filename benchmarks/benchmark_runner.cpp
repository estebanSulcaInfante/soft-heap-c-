#include "dijkstra.hpp"
#include "binary_heap.hpp"
#include "soft_heap.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

using namespace std;

size_t get_memory_kb() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize / 1024;
    }
#endif
    return 0;
}

vector<vector<algorithms::Edge>>
generate_random_graph(int n, int epv, int max_weight, unsigned seed) {
    mt19937 rng(seed);
    uniform_int_distribution<int> vd(0, n - 1);
    uniform_int_distribution<int> wd(1, max_weight);

    vector<vector<algorithms::Edge>> graph(n);
    
    // Pre-allocate
    for (int i = 0; i < n; i++) {
        graph[i].reserve((size_t)epv + 2);
    }

    // Connect sequentially
    for (int i = 0; i < n - 1; i++) {
        int w = wd(rng);
        algorithms::Edge e1; e1.to = i + 1; e1.weight = w;
        algorithms::Edge e2; e2.to = i; e2.weight = w;
        graph[i].push_back(e1);
        graph[i + 1].push_back(e2);
    }

    // Random edges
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

struct BenchResult {
    double time_binary_ms;
    double time_soft_ms;
    double time_std_ms;
    long peak_mem_binary_kb;
    long peak_mem_soft_kb;
    long peak_mem_std_kb;
    int mismatches;
};

BenchResult run_single_test(const vector<vector<algorithms::Edge>>& graph, double epsilon) {
    BenchResult r = {};
    int n = graph.size();

    // 1. Binary Heap
    size_t mem_before_bin = get_memory_kb();
    auto t1 = chrono::high_resolution_clock::now();
    auto dist_bin = algorithms::dijkstra_binary_heap(graph, 0);
    auto t2 = chrono::high_resolution_clock::now();
    size_t mem_after_bin = get_memory_kb();
    
    r.time_binary_ms = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;
    r.peak_mem_binary_kb = mem_after_bin > mem_before_bin ? mem_after_bin - mem_before_bin : 0;

    // 2. Soft Heap
    size_t mem_before_soft = get_memory_kb();
    auto t3 = chrono::high_resolution_clock::now();
    auto dist_soft = algorithms::dijkstra_with_soft_heap(graph, 0, epsilon);
    auto t4 = chrono::high_resolution_clock::now();
    size_t mem_after_soft = get_memory_kb();
    
    r.time_soft_ms = chrono::duration_cast<chrono::microseconds>(t4 - t3).count() / 1000.0;
    r.peak_mem_soft_kb = mem_after_soft > mem_before_soft ? mem_after_soft - mem_before_soft : 0;

    // 3. Std PQ
    size_t mem_before_std = get_memory_kb();
    auto t5 = chrono::high_resolution_clock::now();
    auto dist_std = algorithms::dijkstra_standard(graph, 0);
    auto t6 = chrono::high_resolution_clock::now();
    size_t mem_after_std = get_memory_kb();
    
    r.time_std_ms = chrono::duration_cast<chrono::microseconds>(t6 - t5).count() / 1000.0;
    r.peak_mem_std_kb = mem_after_std > mem_before_std ? mem_after_std - mem_before_std : 0;

    // Discrepancias Soft Heap
    for (int i = 0; i < n; i++) {
        if (dist_bin[i] != dist_soft[i])
            r.mismatches++;
    }

    return r;
}

void print_header() {
    cout << left << setw(8) << "V" << setw(6) << "E/V" << setw(8) << "Eps"
         << setw(12) << "BinH(ms)" << setw(12) << "Soft(ms)" << setw(12) << "Std(ms)"
         << setw(8) << "SH/BH" << setw(12) << "Disc(%)"
         << setw(12) << "MemSH(MB)" << endl;
    cout << string(90, '-') << endl;
}

void print_row(int v, int epv, double eps, const BenchResult& r) {
    double ratio_bin = r.time_soft_ms / r.time_binary_ms;
    double disc_perc = (100.0 * r.mismatches) / v;
    double mem_sh_mb = r.peak_mem_soft_kb / 1024.0;
    
    cout << left << setw(8) << v << setw(6) << epv << setw(8) << eps
         << fixed << setprecision(2)
         << setw(12) << r.time_binary_ms << setw(12) << r.time_soft_ms << setw(12) << r.time_std_ms
         << setw(8) << ratio_bin << setw(12) << disc_perc
         << setw(12) << mem_sh_mb << endl;
}

int main() {
    int max_weight = 100;
    unsigned seed = 42;

    cout << "==========================================================================================" << endl;
    cout << "                         SOFT HEAP FINAL EXPERIMENTS RUNNER                                " << endl;
    cout << "==========================================================================================" << endl;

    // --- EXPERIMENT 1: SCALE ---
    cout << "\n>>> EXPERIMENT 1: SIZE SCALING (Density = 20 E/V, Epsilon = 0.1) <<<" << endl;
    print_header();
    vector<int> scale_vs = {10000, 50000, 100000, 500000};
    for (int v : scale_vs) {
        auto g = generate_random_graph(v, 20, max_weight, seed);
        auto r = run_single_test(g, 0.1);
        print_row(v, 20, 0.1, r);
    }

    // --- EXPERIMENT 2: DENSITY ---
    cout << "\n>>> EXPERIMENT 2: DENSITY SCALING (Size = 50K V, Epsilon = 0.1) <<<" << endl;
    print_header();
    vector<int> density_es = {10, 50, 100, 200};
    for (int e : density_es) {
        auto g = generate_random_graph(50000, e, max_weight, seed);
        auto r = run_single_test(g, 0.1);
        print_row(50000, e, 0.1, r);
    }

    // --- EXPERIMENT 3: EPSILON TRADE-OFF ---
    cout << "\n>>> EXPERIMENT 3: EPSILON EFFECT (Size = 100K V, Density = 50 E/V) <<<" << endl;
    print_header();
    vector<double> epsilons = {0.01, 0.05, 0.10, 0.30, 0.50};
    auto g_eps = generate_random_graph(100000, 50, max_weight, seed);
    for (double eps : epsilons) {
        auto r = run_single_test(g_eps, eps);
        print_row(100000, 50, eps, r);
    }

    // --- EXPERIMENT 4: MEGA GRAPH ---
    cout << "\n>>> EXPERIMENT 4: CLIMAX MEMORY & SCALE TEST (5M V, 200 E/V) <<<" << endl;
    cout << "Generando subgrafo colosal (~1 Billon de aristas, podria tomar memoria RAM significativa)..." << endl;
    
    // Solo lo ejecutamos de a pocos para no reventar maquinas locales pequeï¿½as
    try {
        auto msg = generate_random_graph(5000000, 200, max_weight, seed);
        cout << "Grafo generado exitosamente!" << endl;
        print_header();
        auto r = run_single_test(msg, 0.1);
        print_row(5000000, 200, 0.1, r);
    } catch (const std::bad_alloc& e) {
        cout << "Out of memory fallah: Imposible alocar matriz 5M x 200 en este host." << endl;
    }

    cout << "\nPruebas finalizadas con exito." << endl;
    return 0;
}
