#include "soft_heap.hpp"
#include "binary_heap.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <vector>
#include <random>

using namespace std;

struct DualResult {
    double time_ms;
    unsigned long long ops;
    double ops_per_ms;
};

DualResult bench_binary_insert(const vector<int>& keys, int N) {
    binary_heap::BinaryHeap bh(N);
    auto t1 = chrono::high_resolution_clock::now();
    for (int i = 0; i < N; i++) bh.insert(keys[i], i);
    auto t2 = chrono::high_resolution_clock::now();
    double ms = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;
    unsigned long long ops = bh.get_op_count();
    return {ms, ops, ops / ms};
}

DualResult bench_soft_insert(const vector<int>& keys, int N) {
    soft_heap::SoftHeap sh(0.1);
    auto t1 = chrono::high_resolution_clock::now();
    for (int i = 0; i < N; i++) sh.insert(keys[i], i);
    auto t2 = chrono::high_resolution_clock::now();
    double ms = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;
    unsigned long long ops = sh.get_op_count();
    return {ms, ops, ops / ms};
}

DualResult bench_binary_extract(const vector<int>& keys, int N) {
    binary_heap::BinaryHeap bh(N);
    for (int i = 0; i < N; i++) bh.insert(keys[i], i);
    bh.reset_op_count(); // Solo medir extracciones
    auto t1 = chrono::high_resolution_clock::now();
    while (!bh.empty()) bh.extract_min();
    auto t2 = chrono::high_resolution_clock::now();
    double ms = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;
    unsigned long long ops = bh.get_op_count();
    return {ms, ops, ops / ms};
}

DualResult bench_soft_extract(const vector<int>& keys, int N) {
    soft_heap::SoftHeap sh(0.1);
    for (int i = 0; i < N; i++) sh.insert(keys[i], i);
    sh.reset_op_count(); // Solo medir extracciones
    auto t1 = chrono::high_resolution_clock::now();
    while (!sh.empty()) sh.extract_min();
    auto t2 = chrono::high_resolution_clock::now();
    double ms = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;
    unsigned long long ops = sh.get_op_count();
    return {ms, ops, ops / ms};
}

void print_table_header() {
    cout << left << setw(16) << "Estructura"
         << setw(14) << "Tiempo(ms)"
         << setw(18) << "Ops Teoricas"
         << setw(16) << "Ops/ms"
         << endl;
    cout << string(64, '-') << endl;
}

void print_row(const string& name, const DualResult& r) {
    cout << left << setw(16) << name
         << fixed << setprecision(2)
         << setw(14) << r.time_ms
         << setw(18) << r.ops
         << setw(16) << setprecision(0) << r.ops_per_ms
         << endl;
}

void print_analysis(const DualResult& bh, const DualResult& sh) {
    cout << "\n  [Analisis]\n";
    cout << "  -> Ratio Tiempo (SH/BH):        " << fixed << setprecision(2)
         << (sh.time_ms / bh.time_ms) << "x" << endl;
    cout << "  -> Ratio Ops Teoricas (SH/BH):  " << fixed << setprecision(2)
         << ((double)sh.ops / bh.ops) << "x" << endl;
    cout << "  -> Ratio Eficiencia (BH/SH):    " << fixed << setprecision(2)
         << (bh.ops_per_ms / sh.ops_per_ms) << "x" << endl;
}

int main() {
    cout << "=========================================================================\n";
    cout << "     DUALIDAD: CONTEO TEORICO vs TIEMPO REAL (con ENABLE_OP_COUNT)\n";
    cout << "=========================================================================\n";

#ifndef ENABLE_OP_COUNT
    cout << "\n  *** ADVERTENCIA: Compilado SIN -DENABLE_OP_COUNT ***\n";
    cout << "  *** Los conteos de operaciones seran 0.            ***\n";
    cout << "  *** Recompilar con: g++ -O3 -DENABLE_OP_COUNT ... ***\n\n";
#endif

    mt19937 rng(42);
    uniform_int_distribution<int> wd(1, 1000000);

    vector<int> sizes = {500000, 1000000, 5000000};

    for (int N : sizes) {
        vector<int> keys(N);
        for (int i = 0; i < N; i++) keys[i] = wd(rng);

        // ---- INSERCIONES ----
        cout << "\n>>> INSERCIONES PURAS (N = " << N << ") <<<\n";
        print_table_header();
        auto bh_ins = bench_binary_insert(keys, N);
        auto sh_ins = bench_soft_insert(keys, N);
        print_row("BinaryHeap", bh_ins);
        print_row("SoftHeap", sh_ins);
        print_analysis(bh_ins, sh_ins);

        // ---- EXTRACCIONES ----
        cout << "\n>>> EXTRACCIONES PURAS (N = " << N << ") <<<\n";
        print_table_header();
        auto bh_ext = bench_binary_extract(keys, N);
        auto sh_ext = bench_soft_extract(keys, N);
        print_row("BinaryHeap", bh_ext);
        print_row("SoftHeap", sh_ext);
        print_analysis(bh_ext, sh_ext);
    }

    cout << "\n=========================================================================\n";
    cout << "  Prueba de dualidad finalizada.\n";
    cout << "=========================================================================\n";

    return 0;
}
