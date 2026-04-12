#include "soft_heap.hpp"
#include "pointer_binary_heap.hpp"
#include <chrono>
#include <iostream>
#include <vector>
#include <queue>
#include <random>

using namespace std;

void run_extract_test(int N) {
    cout << "\nN = " << N << " elementos\n";
    cout << "------------------------------------------\n";

    mt19937 rng(42);
    uniform_int_distribution<int> wd(1, 1000000);
    vector<int> keys(N);
    for (int i=0; i<N; i++) keys[i] = wd(rng);

    // 1. Array Binary Heap
    double time_std = 0;
    {
        priority_queue<pair<int,int>, vector<pair<int,int>>, greater<pair<int,int>>> pq;
        for (int i=0; i<N; i++) pq.push({keys[i], i});

        auto t1 = chrono::high_resolution_clock::now();
        while(!pq.empty()) pq.pop();
        auto t2 = chrono::high_resolution_clock::now();
        time_std = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;
        cout << "std::priority_queue (Puro Arreglo): " << time_std << " ms" << endl;
    }

    // 2. Pointer Binary Heap
    double time_ptr = 0;
    {
        pointer_binary_heap::PointerBinaryHeap pb(N);
        for (int i=0; i<N; i++) pb.insert(keys[i], i);

        auto t1 = chrono::high_resolution_clock::now();
        while(!pb.empty()) pb.extract_min();
        auto t2 = chrono::high_resolution_clock::now();
        time_ptr = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;
        cout << "PointerBinaryHeap (Punteros):       " << time_ptr << " ms" << endl;
    }

    // 3. Soft Heap
    double time_soft = 0;
    {
        soft_heap::SoftHeap sh(0.1);
        for (int i=0; i<N; i++) sh.insert(keys[i], i);

        auto t1 = chrono::high_resolution_clock::now();
        while(!sh.empty()) sh.extract_min();
        auto t2 = chrono::high_resolution_clock::now();
        time_soft = chrono::duration_cast<chrono::microseconds>(t2 - t1).count() / 1000.0;
        cout << "SoftHeap (Punteros + Pools):        " << time_soft << " ms" << endl;
    }
    
    cout << "-> Multiplicador (SoftHeap / std::pq):     " << (time_soft / time_std) << "x" << endl;
    cout << "-> Multiplicador (SoftHeap / PtrBinHeap):  " << (time_soft / time_ptr) << "x" << endl;
}

int main() {
    cout << "========================================================\n";
    cout << "    BENCHMARK AISLADO: EXTRACT_MIN (Escalamiento)        \n";
    cout << "========================================================\n";
    
    run_extract_test(1000000);  // 1 Millon
    run_extract_test(5000000);  // 5 Millones
    run_extract_test(10000000); // 10 Millones

    return 0;
}
