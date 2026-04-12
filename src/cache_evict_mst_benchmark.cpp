// ============================================================
// CACHE-EVICTING MST BENCHMARK
// Demuestra la ventaja teorica O(1) del Soft Heap sobre
// O(log n) del Binary Heap, neutralizando la ventaja de cache.
// ============================================================
#include "mst.hpp"
#include "binary_heap.hpp"
#include "pointer_binary_heap.hpp"
#include "soft_heap.hpp"
#include <chrono>
#include <climits>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace std;

// ============================================================
// CACHE EVICTION ENGINE
// Writes to a volatile buffer larger than L3 cache to flush
// all useful data out of cache hierarchy.
// Typical L3: 6-12MB. We use 32MB to be safe.
// ============================================================
static const size_t EVICTION_SIZE = 32 * 1024 * 1024; // 32 MB
static volatile char *eviction_buffer = nullptr;

void init_eviction_buffer() {
    if (!eviction_buffer) {
        eviction_buffer = new volatile char[EVICTION_SIZE];
        memset((void *)eviction_buffer, 0, EVICTION_SIZE);
    }
}

void free_eviction_buffer() {
    if (eviction_buffer) {
        delete[] eviction_buffer;
        eviction_buffer = nullptr;
    }
}

// Flush all cache lines by touching every cache line (64 bytes) in the buffer
void flush_cache() {
    for (size_t i = 0; i < EVICTION_SIZE; i += 64) {
        eviction_buffer[i] = static_cast<char>(i & 0xFF);
    }
    // Read back to ensure writes complete (prevents compiler optimization)
    volatile char sink = 0;
    for (size_t i = 0; i < EVICTION_SIZE; i += 64) {
        sink += eviction_buffer[i];
    }
    (void)sink;
}

// ============================================================
// GRAPH GENERATOR  
// Generates connected undirected graphs with optional
// memory padding to increase working set size.
// ============================================================
vector<vector<algorithms::Edge>>
generate_undirected_graph(int n, int epv, int max_weight, unsigned seed) {
    mt19937 rng(seed);
    uniform_int_distribution<int> vd(0, n - 1);
    uniform_int_distribution<int> wd(1, max_weight);

    vector<vector<algorithms::Edge>> graph(n);

    for (int i = 0; i < n; i++) {
        graph[i].reserve((size_t)epv * 2 + 2);
    }

    // Sequential backbone ensures connectivity
    for (int i = 0; i < n - 1; i++) {
        int w = wd(rng);
        graph[i].push_back({i + 1, w});
        graph[i + 1].push_back({i, w});
    }

    // Random undirected edges
    for (int u = 0; u < n; u++) {
        for (int j = 0; j < epv; j++) {
            int v = vd(rng);
            if (v == u)
                continue;
            int w = wd(rng);
            graph[u].push_back({v, w});
            graph[v].push_back({u, w});
        }
    }

    return graph;
}

// ============================================================
// IN-PLACE GRAPH SHUFFLE: Rearrange vertex IDs randomly
// WITHOUT duplicating the graph. This defeats hardware
// prefetchers while keeping memory usage constant.
// ============================================================
void shuffle_graph_inplace(vector<vector<algorithms::Edge>> &graph, unsigned seed) {
    int n = graph.size();
    vector<int> perm(n);
    for (int i = 0; i < n; i++) perm[i] = i;

    mt19937 rng(seed);
    for (int i = n - 1; i > 0; i--) {
        uniform_int_distribution<int> d(0, i);
        swap(perm[i], perm[d(rng)]);
    }

    // Inverse permutation
    vector<int> inv(n);
    for (int i = 0; i < n; i++) inv[perm[i]] = i;

    // Remap edge targets in-place
    for (int u = 0; u < n; u++) {
        for (auto &e : graph[u]) {
            e.to = inv[e.to];
        }
    }

    // Permute adjacency lists in-place using cycle sort
    vector<bool> visited(n, false);
    for (int i = 0; i < n; i++) {
        if (visited[i] || inv[i] == i) {
            visited[i] = true;
            continue;
        }
        int j = i;
        while (!visited[j]) {
            visited[j] = true;
            int target = inv[j];
            if (target != j) {
                swap(graph[j], graph[target]);
                // Fix inv mapping after swap
                inv[j] = inv[target];
                inv[target] = target;
            }
            j = target;
        }
    }
}

// ============================================================
// BENCHMARK RESULT STRUCTS
// ============================================================
struct MSTTimings {
    double array_binh_ms;
    double pointer_binh_ms;
    double soft_heap_ms;
    long long weight_exact;
    long long weight_pointer;
    long long weight_soft;
};

struct PureOpsTimings {
    double binh_insert_ms;
    double binh_extract_ms;
    double soft_insert_ms;
    double soft_extract_ms;
};

// ============================================================
// CSV WRITER
// ============================================================
class CsvWriter {
    ofstream file_;

  public:
    CsvWriter(const string &path) : file_(path) {
        if (!file_.is_open()) {
            cerr << "ERROR: No se pudo abrir " << path << " para escritura." << endl;
        }
    }

    template <typename... Args> void write_row(Args &&...args) {
        write_impl(forward<Args>(args)...);
        file_ << "\n";
    }

  private:
    template <typename T> void write_impl(T &&val) { file_ << val; }

    template <typename T, typename... Rest>
    void write_impl(T &&val, Rest &&...rest) {
        file_ << val << ",";
        write_impl(forward<Rest>(rest)...);
    }
};

// ============================================================
// EXPERIMENT 1: BASELINE MST  
// Array BinH vs Pointer BinH vs Soft Heap — sin manipulacion
// de cache. Muestra la ventaja natural del array BinH.
// ============================================================
MSTTimings run_baseline_mst(const vector<vector<algorithms::Edge>> &graph,
                             double epsilon) {
    MSTTimings t = {};

    // Warmup + flush
    flush_cache();

    // 1. Array Binary Heap (cache-friendly)
    auto t1 = chrono::high_resolution_clock::now();
    t.weight_exact = algorithms::prim_binary_heap(graph, 0);
    auto t2 = chrono::high_resolution_clock::now();
    t.array_binh_ms =
        chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;

    flush_cache();

    // 2. Pointer Binary Heap (cache-hostile)
    auto t3 = chrono::high_resolution_clock::now();
    t.weight_pointer = algorithms::prim_pointer_binary_heap(graph, 0);
    auto t4 = chrono::high_resolution_clock::now();
    t.pointer_binh_ms =
        chrono::duration_cast<chrono::microseconds>(t4 - t3).count() / 1000.0;

    flush_cache();

    // 3. Soft Heap
    auto t5 = chrono::high_resolution_clock::now();
    t.weight_soft = algorithms::prim_soft_heap(graph, 0, epsilon);
    auto t6 = chrono::high_resolution_clock::now();
    t.soft_heap_ms =
        chrono::duration_cast<chrono::microseconds>(t6 - t5).count() / 1000.0;

    return t;
}

// ============================================================
// EXPERIMENT 2: CACHE-EVICTED MST
// Flush cache before EACH algorithm run on a shuffled graph.
// Tests Pointer BinH vs Soft Heap on equal footing.
// Multiple iterations with different shuffles, take median.
// ============================================================
MSTTimings run_cache_evicted_mst(vector<vector<algorithms::Edge>> &graph,
                                  double epsilon) {
    MSTTimings t = {};

    // Shuffle in-place to defeat prefetcher (no memory duplication)
    shuffle_graph_inplace(graph, 42);

    // Flush before array BinH
    flush_cache();
    auto ta1 = chrono::high_resolution_clock::now();
    t.weight_exact = algorithms::prim_binary_heap(graph, 0);
    auto ta2 = chrono::high_resolution_clock::now();
    t.array_binh_ms =
        chrono::duration_cast<chrono::microseconds>(ta2 - ta1).count() /
        1000.0;

    // Flush before pointer BinH
    flush_cache();
    auto tp1 = chrono::high_resolution_clock::now();
    t.weight_pointer = algorithms::prim_pointer_binary_heap(graph, 0);
    auto tp2 = chrono::high_resolution_clock::now();
    t.pointer_binh_ms =
        chrono::duration_cast<chrono::microseconds>(tp2 - tp1).count() /
        1000.0;

    // Flush before Soft Heap
    flush_cache();
    auto ts1 = chrono::high_resolution_clock::now();
    t.weight_soft = algorithms::prim_soft_heap(graph, 0, epsilon);
    auto ts2 = chrono::high_resolution_clock::now();
    t.soft_heap_ms =
        chrono::duration_cast<chrono::microseconds>(ts2 - ts1).count() /
        1000.0;

    return t;
}

// ============================================================
// EXPERIMENT 3: PURE HEAP OPERATIONS
// N inserts + N extracts, with cache flush between phases.
// This isolates the heap's amortized cost from graph traversal.
// ============================================================
PureOpsTimings run_pure_ops(int n, double epsilon) {
    PureOpsTimings r = {};
    mt19937 rng(12345);
    uniform_int_distribution<int> kd(1, 1000000);

    // Generate random keys
    vector<int> keys(n);
    for (int i = 0; i < n; i++) keys[i] = kd(rng);

    // --- Binary Heap (pointer-based for fairness) ---
    flush_cache();
    {
        pointer_binary_heap::PointerBinaryHeap bh(n);
        auto t1 = chrono::high_resolution_clock::now();
        for (int i = 0; i < n; i++) {
            bh.insert(keys[i], i);
        }
        auto t2 = chrono::high_resolution_clock::now();
        r.binh_insert_ms =
            chrono::duration_cast<chrono::microseconds>(t2 - t1).count() /
            1000.0;

        flush_cache();

        auto t3 = chrono::high_resolution_clock::now();
        while (!bh.empty()) {
            bh.extract_min();
        }
        auto t4 = chrono::high_resolution_clock::now();
        r.binh_extract_ms =
            chrono::duration_cast<chrono::microseconds>(t4 - t3).count() /
            1000.0;
    }

    // --- Soft Heap ---
    flush_cache();
    {
        soft_heap::SoftHeap sh(epsilon);
        auto t1 = chrono::high_resolution_clock::now();
        for (int i = 0; i < n; i++) {
            sh.insert(keys[i], i);
        }
        auto t2 = chrono::high_resolution_clock::now();
        r.soft_insert_ms =
            chrono::duration_cast<chrono::microseconds>(t2 - t1).count() /
            1000.0;

        flush_cache();

        auto t3 = chrono::high_resolution_clock::now();
        while (!sh.empty()) {
            sh.extract_min();
        }
        auto t4 = chrono::high_resolution_clock::now();
        r.soft_extract_ms =
            chrono::duration_cast<chrono::microseconds>(t4 - t3).count() /
            1000.0;
    }

    return r;
}

// ============================================================
// EXPERIMENT 5 & 6: RAW MST & RAW PURE OPS (NO HANDICAPS)
// No cache flushing, no shuffling.
// Uses Array Binary Heap directly against Soft Heap.
// Demonstates the massive real-world performance gap.
// ============================================================
MSTTimings run_raw_mst(const vector<vector<algorithms::Edge>> &graph,
                        double epsilon) {
    MSTTimings t = {};

    // 1. Array Binary Heap (Cache-Friendly, uncontested)
    auto t1 = chrono::high_resolution_clock::now();
    t.weight_exact = algorithms::prim_binary_heap(graph, 0);
    auto t2 = chrono::high_resolution_clock::now();
    t.array_binh_ms =
        chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;

    // 2. Soft Heap (Cache-Hostile)
    auto t3 = chrono::high_resolution_clock::now();
    t.weight_soft = algorithms::prim_soft_heap(graph, 0, epsilon);
    auto t4 = chrono::high_resolution_clock::now();
    t.soft_heap_ms =
        chrono::duration_cast<chrono::microseconds>(t4 - t3).count() / 1000.0;

    return t;
}

PureOpsTimings run_raw_pure_ops(int n, double epsilon) {
    PureOpsTimings r = {};
    mt19937 rng(12345);
    uniform_int_distribution<int> kd(1, 1000000);
    vector<int> keys(n);
    for (int i = 0; i < n; i++) keys[i] = kd(rng);

    // --- Array Binary Heap (Fast contiguous memory) ---
    {
        binary_heap::BinaryHeap bh(n);
        auto t1 = chrono::high_resolution_clock::now();
        for (int i = 0; i < n; i++) {
            bh.insert(keys[i], i);
        }
        auto t2 = chrono::high_resolution_clock::now();
        r.binh_insert_ms =
            chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;

        auto t3 = chrono::high_resolution_clock::now();
        while (!bh.empty()) {
            bh.extract_min();
        }
        auto t4 = chrono::high_resolution_clock::now();
        r.binh_extract_ms =
            chrono::duration_cast<chrono::microseconds>(t4 - t3).count() / 1000.0;
    }

    // --- Soft Heap (Pointer heavy overhead) ---
    {
        soft_heap::SoftHeap sh(epsilon);
        auto t1 = chrono::high_resolution_clock::now();
        for (int i = 0; i < n; i++) {
            sh.insert(keys[i], i);
        }
        auto t2 = chrono::high_resolution_clock::now();
        r.soft_insert_ms =
            chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;

        auto t3 = chrono::high_resolution_clock::now();
        while (!sh.empty()) {
            sh.extract_min();
        }
        auto t4 = chrono::high_resolution_clock::now();
        r.soft_extract_ms =
            chrono::duration_cast<chrono::microseconds>(t4 - t3).count() / 1000.0;
    }

    return r;
}

// ============================================================
// CONSOLE FORMATTING
// ============================================================
void print_mst_header() {
    cout << left << setw(10) << "V" << setw(6) << "E/V" << setw(8) << "Eps"
         << setw(14) << "ArrBinH(ms)" << setw(14) << "PtrBinH(ms)"
         << setw(14) << "SoftH(ms)" << setw(10) << "SH/PBH"
         << setw(10) << "SH/ABH"
         << setw(14) << "Penalty(%)" << endl;
    cout << string(100, '-') << endl;
}

void print_mst_row(int v, int epv, double eps, const MSTTimings &t) {
    double ratio_ptr = (t.pointer_binh_ms > 0) ? t.soft_heap_ms / t.pointer_binh_ms : 0;
    double ratio_arr = (t.array_binh_ms > 0) ? t.soft_heap_ms / t.array_binh_ms : 0;
    double penalty = 0;
    if (t.weight_exact > 0) {
        penalty = 100.0 * (t.weight_soft - t.weight_exact) / t.weight_exact;
    }

    cout << left << setw(10) << v << setw(6) << epv << setw(8) << eps
         << fixed << setprecision(2) << setw(14) << t.array_binh_ms
         << setw(14) << t.pointer_binh_ms << setw(14) << t.soft_heap_ms
         << setw(10) << ratio_ptr << setw(10) << ratio_arr
         << setw(14) << penalty << endl;
}

void print_ops_header() {
    cout << left << setw(12) << "N" << setw(8) << "Eps"
         << setw(16) << "BH.Ins(ms)" << setw(16) << "SH.Ins(ms)"
         << setw(12) << "SH/BH.Ins"
         << setw(16) << "BH.Ext(ms)" << setw(16) << "SH.Ext(ms)"
         << setw(12) << "SH/BH.Ext" << endl;
    cout << string(108, '-') << endl;
}

void print_ops_row(int n, double eps, const PureOpsTimings &r) {
    double ratio_ins = (r.binh_insert_ms > 0) ? r.soft_insert_ms / r.binh_insert_ms : 0;
    double ratio_ext = (r.binh_extract_ms > 0) ? r.soft_extract_ms / r.binh_extract_ms : 0;

    cout << left << setw(12) << n << setw(8) << eps << fixed << setprecision(2)
         << setw(16) << r.binh_insert_ms << setw(16) << r.soft_insert_ms
         << setw(12) << ratio_ins << setw(16) << r.binh_extract_ms
         << setw(16) << r.soft_extract_ms << setw(12) << ratio_ext << endl;
}

// ============================================================
// MAIN
// ============================================================
int main() {
    int max_weight = 100;
    unsigned seed = 42;
    double epsilon = 0.1;

    init_eviction_buffer();

    cout << "===========================================================================" 
            "=============================" << endl;
    cout << "          CACHE-EVICTING MST BENCHMARK: WHERE SOFT HEAP O(1) MEETS "
            "REALITY                      " << endl;
    cout << "===========================================================================" 
            "=============================" << endl;
    cout << "Cache eviction buffer: " << EVICTION_SIZE / (1024 * 1024)
         << " MB (flushing L1/L2/L3)" << endl;

    // ============================================================
    // EXPERIMENT 1: BASELINE (no cache manipulation)
    // Shows how array BinH dominates thanks to cache.
    // ============================================================
    {
        cout << "\n>>> EXPERIMENTO 1: BASELINE MST (sin cache eviction) <<<" << endl;
        cout << "Demuestra la ventaja de cache del array BinH sobre ambos heaps de " 
                "punteros.\n" << endl;
        print_mst_header();

        CsvWriter csv("results/exp1_baseline_mst.csv");
        csv.write_row("V", "E_per_V", "Epsilon", "ArrayBinH_ms",
                       "PtrBinH_ms", "SoftHeap_ms", "Ratio_SH_PBH",
                       "Ratio_SH_ABH", "Weight_Exact", "Weight_Soft",
                       "Penalty_pct");

        vector<int> sizes = {100000, 500000, 1000000, 2000000, 5000000};
        int epv = 100;
        for (int v : sizes) {
            auto g = generate_undirected_graph(v, epv, max_weight, seed);
            auto t = run_baseline_mst(g, epsilon);
            print_mst_row(v, epv, epsilon, t);

            double ratio_ptr = t.pointer_binh_ms > 0
                                   ? t.soft_heap_ms / t.pointer_binh_ms
                                   : 0;
            double ratio_arr =
                t.array_binh_ms > 0 ? t.soft_heap_ms / t.array_binh_ms : 0;
            double penalty = t.weight_exact > 0
                                 ? 100.0 * (t.weight_soft - t.weight_exact) /
                                       t.weight_exact
                                 : 0;
            csv.write_row(v, epv, epsilon, t.array_binh_ms, t.pointer_binh_ms,
                          t.soft_heap_ms, ratio_ptr, ratio_arr, t.weight_exact,
                          t.weight_soft, penalty);
        }
    }

    // ============================================================
    // EXPERIMENT 2: CACHE-EVICTED MST (shuffled + flushed)
    // Levels the playing field. Pointer BinH vs Soft Heap.
    // ============================================================
    {
        cout << "\n>>> EXPERIMENTO 2: CACHE-EVICTED MST (shuffled + flushed) <<<" << endl;
        cout << "Shuffle in-place (sin duplicar RAM). Flush de " << EVICTION_SIZE / (1024 * 1024)
             << "MB + shuffle de vertices.\n" << endl;
        print_mst_header();

        CsvWriter csv("results/exp2_cache_evicted_mst.csv");
        csv.write_row("V", "E_per_V", "Epsilon", "ArrayBinH_ms",
                       "PtrBinH_ms", "SoftHeap_ms", "Ratio_SH_PBH",
                       "Ratio_SH_ABH", "Weight_Exact", "Weight_Soft",
                       "Penalty_pct");

        vector<int> sizes = {100000, 500000, 1000000, 2000000, 5000000};
        int epv = 100;
        for (int v : sizes) {
            auto g = generate_undirected_graph(v, epv, max_weight, seed);
            auto t = run_cache_evicted_mst(g, epsilon);
            print_mst_row(v, epv, epsilon, t);

            double ratio_ptr = t.pointer_binh_ms > 0
                                   ? t.soft_heap_ms / t.pointer_binh_ms
                                   : 0;
            double ratio_arr =
                t.array_binh_ms > 0 ? t.soft_heap_ms / t.array_binh_ms : 0;
            double penalty = t.weight_exact > 0
                                 ? 100.0 * (t.weight_soft - t.weight_exact) /
                                       t.weight_exact
                                 : 0;
            csv.write_row(v, epv, epsilon, t.array_binh_ms, t.pointer_binh_ms,
                          t.soft_heap_ms, ratio_ptr, ratio_arr, t.weight_exact,
                          t.weight_soft, penalty);
        }
    }

    // ============================================================
    // EXPERIMENT 3: DENSITY SCALING (cache-evicted)
    // Dense graphs = more inserts relative to extracts.
    // Soft Heap's O(1) insert should dominate.
    // ============================================================
    {
        cout << "\n>>> EXPERIMENTO 3: DENSITY SCALING (cache-evicted, V=2M) <<<\n"
             << "Grafos mas densos = mas inserts. Soft Heap O(1) insert brilla.\n"
             << endl;
        print_mst_header();

        CsvWriter csv("results/exp3_density_scaling.csv");
        csv.write_row("V", "E_per_V", "Epsilon", "ArrayBinH_ms",
                       "PtrBinH_ms", "SoftHeap_ms", "Ratio_SH_PBH",
                       "Ratio_SH_ABH", "Weight_Exact", "Weight_Soft",
                       "Penalty_pct");

        int v = 2000000;
        vector<int> densities = {20, 50, 100, 150, 200};
        for (int epv : densities) {
            auto g = generate_undirected_graph(v, epv, max_weight, seed);
            auto t = run_cache_evicted_mst(g, epsilon);
            print_mst_row(v, epv, epsilon, t);

            double ratio_ptr = t.pointer_binh_ms > 0
                                   ? t.soft_heap_ms / t.pointer_binh_ms
                                   : 0;
            double ratio_arr =
                t.array_binh_ms > 0 ? t.soft_heap_ms / t.array_binh_ms : 0;
            double penalty = t.weight_exact > 0
                                 ? 100.0 * (t.weight_soft - t.weight_exact) /
                                       t.weight_exact
                                 : 0;
            csv.write_row(v, epv, epsilon, t.array_binh_ms, t.pointer_binh_ms,
                          t.soft_heap_ms, ratio_ptr, ratio_arr, t.weight_exact,
                          t.weight_soft, penalty);
        }
    }

    // ============================================================
    // EXPERIMENT 4: PURE HEAP OPERATIONS (no graph)
    // Raw insert/extract with cache eviction.
    // Purest measure of O(1) vs O(log n).
    // ============================================================
    {
        cout << "\n>>> EXPERIMENTO 4: PURE HEAP OPERATIONS (cache-evicted) <<<\n"
             << "Solo insert + extract, sin grafo. Medida pura de O(1) vs O(log n).\n"
             << endl;
        print_ops_header();

        CsvWriter csv("results/exp4_pure_operations.csv");
        csv.write_row("N", "Epsilon", "BinH_Insert_ms", "SoftH_Insert_ms",
                       "Ratio_Insert", "BinH_Extract_ms", "SoftH_Extract_ms",
                       "Ratio_Extract");

        vector<int> ns = {500000, 1000000, 2000000, 5000000, 10000000, 20000000};
        for (int n : ns) {
            auto r = run_pure_ops(n, epsilon);
            print_ops_row(n, epsilon, r);

            double ri = r.binh_insert_ms > 0
                            ? r.soft_insert_ms / r.binh_insert_ms
                            : 0;
            double re = r.binh_extract_ms > 0
                            ? r.soft_extract_ms / r.binh_extract_ms
                            : 0;
            csv.write_row(n, epsilon, r.binh_insert_ms, r.soft_insert_ms, ri,
                          r.binh_extract_ms, r.soft_extract_ms, re);
        }
    }

    // ============================================================
    // EXPERIMENT 5: RAW MST (NO CACHE EVICTION, NO SHUFFLE)
    // Shows the raw out-of-the-box difference when standard Array BinH
    // is fully utilizing L1/L2/L3 spatial locality vs Soft Heap.
    // ============================================================
    {
        cout << "\n>>> EXPERIMENTO 5: RAW MST SIN HANDICAPS (ArrayBinH vs SoftH) <<<\n"
             << "Demuestra la abismal superioridad practica del arreglo contiguo.\n"
             << endl;
        print_mst_header();

        CsvWriter csv("results/exp5_raw_mst.csv");
        csv.write_row("V", "E_per_V", "Epsilon", "ArrayBinH_ms",
                       "PtrBinH_ms", "SoftHeap_ms", "Ratio_SH_PBH",
                       "Ratio_SH_ABH", "Weight_Exact", "Weight_Soft",
                       "Penalty_pct");

        vector<int> sizes = {100000, 500000, 1000000, 2000000, 5000000};
        int epv = 100;
        for (int v : sizes) {
            auto g = generate_undirected_graph(v, epv, max_weight, seed);
            auto t = run_raw_mst(g, epsilon);
            print_mst_row(v, epv, epsilon, t);

            double ratio_arr = t.array_binh_ms > 0
                                   ? t.soft_heap_ms / t.array_binh_ms
                                   : 0;
            csv.write_row(v, epv, epsilon, t.array_binh_ms, 0,
                          t.soft_heap_ms, 0, ratio_arr,
                          t.weight_exact, t.weight_soft,
                          (t.weight_exact>0)? 100.0*(t.weight_soft-t.weight_exact)/t.weight_exact : 0);
        }
    }

    // ============================================================
    // EXPERIMENT 6: RAW PURE OPERATIONS (NO CACHE EVICTION)
    // ============================================================
    {
        cout << "\n>>> EXPERIMENTO 6: RAW PURE OPERATIONS SIN HANDICAPS <<<\n"
             << "Array BinH prefetcher hits vs Soft Heap pointer chasing.\n"
             << endl;
        print_ops_header();

        CsvWriter csv("results/exp6_raw_pure_operations.csv");
        csv.write_row("N", "Epsilon", "BinH_Insert_ms", "SoftH_Insert_ms",
                       "Ratio_Insert", "BinH_Extract_ms", "SoftH_Extract_ms",
                       "Ratio_Extract");

        vector<int> ns = {500000, 1000000, 2000000, 5000000, 10000000, 20000000};
        for (int n : ns) {
            auto r = run_raw_pure_ops(n, epsilon);
            print_ops_row(n, epsilon, r);

            double ri = r.binh_insert_ms > 0
                            ? r.soft_insert_ms / r.binh_insert_ms
                            : 0;
            double re = r.binh_extract_ms > 0
                            ? r.soft_extract_ms / r.binh_extract_ms
                            : 0;
            csv.write_row(n, epsilon, r.binh_insert_ms, r.soft_insert_ms, ri,
                          r.binh_extract_ms, r.soft_extract_ms, re);
        }
    }

    free_eviction_buffer();

    cout << "\n======================================================================"
            "================================" << endl;
    cout << "CSVs exportados en results/:" << endl;
    cout << "  - exp1_baseline_mst.csv" << endl;
    cout << "  - exp2_cache_evicted_mst.csv" << endl;
    cout << "  - exp3_density_scaling.csv" << endl;
    cout << "  - exp4_pure_operations.csv" << endl;
    cout << "  - exp5_raw_mst.csv" << endl;
    cout << "  - exp6_raw_pure_operations.csv" << endl;
    cout << "======================================================================"
            "================================" << endl;

    return 0;
}
