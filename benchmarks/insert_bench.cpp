#include "soft_heap.hpp"
#include <chrono>
#include <iostream>
#include <vector>
#include <random>

using namespace std;

int main() {
    int N = 20000000; // 20 Millones
    cout << "========================================================\n";
    cout << "    BENCHMARK: INSERTS POR TASA DE ERROR (N = 20M)      \n";
    cout << "========================================================\n\n";
    
    // Generar datos aleatorios
    mt19937 rng(42);
    uniform_int_distribution<int> wd(1, 1000000);
    vector<int> keys(N);
    for (int i=0; i<N; i++) keys[i] = wd(rng);

    vector<double> epsilons = {0.05, 0.10, 0.30, 0.50, 0.90};

    for (double eps : epsilons) {
        soft_heap::SoftHeap sh(eps);
        auto t1 = chrono::high_resolution_clock::now();
        for (int i=0; i<N; i++) sh.insert(keys[i], i);
        auto t2 = chrono::high_resolution_clock::now();
        cout << "SoftHeap (Error = " << (eps * 100) << "%): " 
             << chrono::duration_cast<chrono::milliseconds>(t2 - t1).count() << " ms" << endl;
    }

    return 0;
}
