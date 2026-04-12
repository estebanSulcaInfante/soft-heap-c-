#include "soft_heap.hpp"
#include "binary_heap.hpp"
#include "dijkstra.hpp"
#include <iostream>
#include <random>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

size_t get_memory_kb() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize / 1024;
    }
#endif
    return 0;
}

int main() {
    using namespace std;

    cout << "=== Tamanos de structs (bytes) ===" << endl;
    cout << "  Element:   " << sizeof(Element) << endl;
    cout << "  Item:      " << sizeof(Item) << endl;
    cout << "  Node:      " << sizeof(Node) << endl;
    cout << "  Head:      " << sizeof(Head) << endl;
    cout << "  HeapEntry: " << sizeof(binary_heap::HeapEntry) << endl;
    cout << "  Edge:      " << sizeof(algorithms::Edge) << endl;
    cout << endl;

    int n = 5000000;
    int epv = 200;
    int max_weight = 100;
    unsigned seed = 42;

    size_t mem_start = get_memory_kb();
    cout << "Memoria inicial: " << mem_start << " KB" << endl;

    // Generar grafo
    mt19937 rng(seed);
    uniform_int_distribution<int> vd(0, n - 1);
    uniform_int_distribution<int> wd(1, max_weight);

    vector<vector<algorithms::Edge>> graph(n);
    
    // Pre-allocate memory to avoid huge spikes during push_back
    for (int i = 0; i < n; i++) {
        graph[i].reserve(epv + 2);
    }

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

    size_t mem_graph = get_memory_kb();
    cout << "Despues de generar grafo: " << mem_graph << " KB (+"
         << (mem_graph - mem_start) << " KB)" << endl;

    // Test Binary Heap Dijkstra
    {
        size_t mem_before = get_memory_kb();
        auto dist = algorithms::dijkstra_binary_heap(graph, 0);
        size_t mem_after = get_memory_kb();
        cout << "BinaryHeap Dijkstra peak: " << mem_after << " KB (+"
             << (mem_after - mem_before) << " KB sobre grafo)" << endl;
    }

    // Test Soft Heap Dijkstra
    {
        size_t mem_before = get_memory_kb();
        auto dist = algorithms::dijkstra_with_soft_heap(graph, 0);
        size_t mem_after = get_memory_kb();
        cout << "SoftHeap Dijkstra peak:   " << mem_after << " KB (+"
             << (mem_after - mem_before) << " KB sobre grafo)" << endl;
    }

    // Test std::pq Dijkstra
    {
        size_t mem_before = get_memory_kb();
        auto dist = algorithms::dijkstra_standard(graph, 0);
        size_t mem_after = get_memory_kb();
        cout << "std::pq Dijkstra peak:    " << mem_after << " KB (+"
             << (mem_after - mem_before) << " KB sobre grafo)" << endl;
    }

    size_t mem_end = get_memory_kb();
    cout << endl;
    cout << "Memoria final total: " << mem_end << " KB ("
         << (mem_end / 1024) << " MB)" << endl;

    return 0;
}
