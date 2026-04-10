#include "dijkstra.hpp"
// #include "soft_heap.hpp"
#include <iostream>
#include <vector>

using namespace std;

int main() {
    cout << "Starting Soft Heap + Dijkstra Performance Tests..."
         << endl; // 1. Generate or load a random graph
    int num_vertices = 1000;
    vector<vector<algorithms::Edge>> graph(num_vertices);

    // Example: add some edges
    // ...

    // 2. Run Dijkstra with Standard Priority Queue
    // auto dist_std = algorithms::dijkstra_standard(graph, 0);

    // 3. Run Dijkstra with Soft Heap
    // auto dist_sh = algorithms::dijkstra_with_soft_heap(graph, 0);

    // 4. Compare results and execution times

    cout << "Tests complete." << endl;

    return 0;
}
