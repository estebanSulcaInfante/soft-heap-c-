#include "dijkstra.hpp"
#include "binary_heap.hpp"
#include "soft_heap.hpp"
#include <climits>
#include <queue>
#include <vector>

namespace algorithms {

// ============================================================
// Dijkstra con Binary Heap manual (comparacion justa)
// ============================================================
std::vector<int>
dijkstra_binary_heap(const std::vector<std::vector<Edge>> &graph, int start) {
    int n = graph.size();
    std::vector<int> dist(n, INT_MAX);
    dist[start] = 0;

    binary_heap::BinaryHeap pq;
    pq.reserve(n);
    pq.insert(0, start);

    while (!pq.empty()) {
        auto min_entry = pq.extract_min();
        int d = min_entry.key;
        int u = min_entry.vertex;

        if (d > dist[u])
            continue;

        for (const auto &edge : graph[u]) {
            int v = edge.to;
            int w = edge.weight;

            if (dist[u] + w < dist[v]) {
                dist[v] = dist[u] + w;
                pq.insert(dist[v], v);
            }
        }
    }

    return dist;
}

// ============================================================
// Dijkstra con Soft Heap
// ============================================================
std::vector<int> dijkstra_with_soft_heap(
    const std::vector<std::vector<Edge>> &graph, int start, double epsilon) {
    int n = graph.size();
    std::vector<int> dist(n, INT_MAX);
    std::vector<bool> visited(n, false);
    dist[start] = 0;

    soft_heap::SoftHeap pq(epsilon);
    pq.insert(0, start);

    while (!pq.empty()) {
        Element min_elem = pq.extract_min();
        int u = min_elem.vertex;

        if (visited[u])
            continue;
        visited[u] = true;

        for (const auto &edge : graph[u]) {
            int v = edge.to;
            int w = edge.weight;

            if (!visited[v] && dist[u] + w < dist[v]) {
                dist[v] = dist[u] + w;
                pq.insert(dist[v], v);
            }
        }
    }

    return dist;
}

// ============================================================
// Dijkstra con std::priority_queue (referencia)
// ============================================================
std::vector<int>
dijkstra_standard(const std::vector<std::vector<Edge>> &graph, int start) {
    int n = graph.size();
    std::vector<int> dist(n, INT_MAX);
    dist[start] = 0;

    using pii = std::pair<int, int>;
    std::priority_queue<pii, std::vector<pii>, std::greater<pii>> pq;
    pq.push({0, start});

    while (!pq.empty()) {
        int d = pq.top().first;
        int u = pq.top().second;
        pq.pop();

        if (d > dist[u])
            continue;

        for (const auto &edge : graph[u]) {
            int v = edge.to;
            int weight = edge.weight;

            if (dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                pq.push({dist[v], v});
            }
        }
    }

    return dist;
}

} // namespace algorithms
