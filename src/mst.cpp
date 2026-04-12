#include "mst.hpp"
#include "binary_heap.hpp"
#include "pointer_binary_heap.hpp"
#include "soft_heap.hpp"
#include <queue>
#include <climits>

namespace algorithms {

// ============================================================
// Prim con std::priority_queue (Perezoso)
// ============================================================
long long prim_standard(const std::vector<std::vector<Edge>> &graph, int start) {
    int n = graph.size();
    long long total_weight = 0;
    std::vector<bool> in_mst(n, false);
    std::vector<int> min_weight(n, INT_MAX);

    using PII = std::pair<int, int>;
    std::priority_queue<PII, std::vector<PII>, std::greater<PII>> pq;

    min_weight[start] = 0;
    pq.push({0, start});

    while (!pq.empty()) {
        auto [w, u] = pq.top();
        pq.pop();

        if (in_mst[u]) continue;
        
        in_mst[u] = true;
        total_weight += min_weight[u]; // true edge weight

        for (const auto &edge : graph[u]) {
            int v = edge.to;
            int weight = edge.weight;
            if (!in_mst[v] && weight < min_weight[v]) {
                min_weight[v] = weight;
                pq.push({weight, v});
            }
        }
    }
    return total_weight;
}

// ============================================================
// Prim con Binary Heap Manual (Estricto - con decrease_key)
// ============================================================
long long prim_binary_heap(const std::vector<std::vector<Edge>> &graph, int start) {
    int n = graph.size();
    long long total_weight = 0;
    std::vector<bool> in_mst(n, false);
    std::vector<int> min_weight(n, INT_MAX);

    binary_heap::BinaryHeap bh(n);

    min_weight[start] = 0;
    bh.insert(0, start);

    while (!bh.empty()) {
        auto [w, u] = bh.extract_min();
        
        in_mst[u] = true;
        total_weight += min_weight[u]; // true edge weight

        for (const auto &edge : graph[u]) {
            int v = edge.to;
            int weight = edge.weight;
            if (!in_mst[v] && weight < min_weight[v]) {
                if (min_weight[v] == INT_MAX) {
                    bh.insert(weight, v);
                } else {
                    bh.decrease_key(v, weight);
                }
                min_weight[v] = weight;
            }
        }
    }
    return total_weight;
}

// ============================================================
// Prim con Soft Heap (Perezoso Aproximado)
// ============================================================
long long prim_soft_heap(const std::vector<std::vector<Edge>> &graph, int start, double epsilon) {
    int n = graph.size();
    long long total_weight = 0;
    std::vector<bool> in_mst(n, false);
    std::vector<int> min_weight(n, INT_MAX);

    soft_heap::SoftHeap sh(epsilon);

    min_weight[start] = 0;
    sh.insert(0, start);

    while (!sh.empty()) {
        Element min_elem = sh.extract_min();
        int corrupted_w = min_elem.key;
        int u = min_elem.vertex;
        
        if (in_mst[u]) continue;
        
        in_mst[u] = true;
        total_weight += min_weight[u]; // true edge weight of the exact edge chosen

        for (const auto &edge : graph[u]) {
            int v = edge.to;
            int weight = edge.weight;
            if (!in_mst[v] && weight < min_weight[v]) {
                min_weight[v] = weight;
                sh.insert(weight, v);
            }
        }
    }
    return total_weight;
}

// ============================================================
// Prim con Pointer-Binary-Heap (Cache Penalty Justo)
// ============================================================
long long prim_pointer_binary_heap(const std::vector<std::vector<Edge>> &graph, int start) {
    int n = graph.size();
    long long total_weight = 0;
    std::vector<bool> in_mst(n, false);
    std::vector<int> min_weight(n, INT_MAX);

    pointer_binary_heap::PointerBinaryHeap pbh(n);

    min_weight[start] = 0;
    pbh.insert(0, start);

    while (!pbh.empty()) {
        auto top = pbh.extract_min();
        int u = top.vertex;

        if (in_mst[u]) continue;

        in_mst[u] = true;
        total_weight += min_weight[u];

        for (const auto &edge : graph[u]) {
            int v = edge.to;
            int weight = edge.weight;
            if (!in_mst[v] && weight < min_weight[v]) {
                if (min_weight[v] == INT_MAX) {
                    pbh.insert(weight, v);
                } else {
                    pbh.decrease_key(v, weight);
                }
                min_weight[v] = weight;
            }
        }
    }
    return total_weight;
}

} // namespace algorithms
