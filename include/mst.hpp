#ifndef MST_HPP
#define MST_HPP

#include "dijkstra.hpp" // For the Edge struct
#include <vector>

namespace algorithms {

// Algoritmo puro de Prim con std::priority_queue (arbol exacto)
long long prim_standard(const std::vector<std::vector<Edge>> &graph, int start = 0);

// Algoritmo puro de Prim con BinaryHeap (arbol exacto, rapido)
long long prim_binary_heap(const std::vector<std::vector<Edge>> &graph, int start = 0);

// Algoritmo de Prim usando el Soft Heap (arbol aproximado)
long long prim_soft_heap(const std::vector<std::vector<Edge>> &graph, int start = 0, double epsilon = 0.1);

// Prim con Pointer-Binary-Heap (misma penalizacion de cache que Soft Heap)
long long prim_pointer_binary_heap(const std::vector<std::vector<Edge>> &graph, int start = 0);

} // namespace algorithms

#endif // MST_HPP
