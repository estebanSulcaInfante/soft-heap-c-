#ifndef DIJKSTRA_HPP
#define DIJKSTRA_HPP

#include <vector>

namespace algorithms {

struct Edge {
    int to;
    int weight;
};

// Returns a vector of shortest distances from the 'start' node.
// We will test passing our soft_heap implementation to this algorithm.
std::vector<int> dijkstra_with_soft_heap(const std::vector<std::vector<Edge>>& graph, int start);

// Standard priority_queue implementation for baseline performance metrics.
std::vector<int> dijkstra_standard(const std::vector<std::vector<Edge>>& graph, int start);

} // namespace algorithms

#endif // DIJKSTRA_HPP
