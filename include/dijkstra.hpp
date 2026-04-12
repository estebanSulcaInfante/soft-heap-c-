#ifndef DIJKSTRA_HPP
#define DIJKSTRA_HPP

#include <vector>

namespace algorithms {

struct Edge {
    int to;
    int weight;
};

// Dijkstra con nuestro Binary Heap manual (baseline justo)
std::vector<int>
dijkstra_binary_heap(const std::vector<std::vector<Edge>> &graph, int start);

// Dijkstra con Soft Heap (el que queremos evaluar)
std::vector<int>
dijkstra_with_soft_heap(const std::vector<std::vector<Edge>> &graph, int start, double epsilon = 0.1);

// Dijkstra con std::priority_queue (referencia adicional)
std::vector<int>
dijkstra_standard(const std::vector<std::vector<Edge>> &graph, int start);

} // namespace algorithms

#endif // DIJKSTRA_HPP
