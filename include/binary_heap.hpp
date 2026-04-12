#ifndef BINARY_HEAP_HPP
#define BINARY_HEAP_HPP

#include <vector>
#include "op_counter.hpp"

// ============================================================
// Binary Min-Heap: implementacion manual con array.
// Misma interfaz que SoftHeap para comparacion justa.
// ============================================================
namespace binary_heap {

struct HeapEntry {
    int key;
    int vertex;
};

class BinaryHeap {
  private:
    std::vector<HeapEntry> data_;
    std::vector<int> pos_;
    OP_COUNT_DECL

    void swap_nodes(int i, int j) {
        pos_[data_[i].vertex] = j;
        pos_[data_[j].vertex] = i;
        HeapEntry tmp = data_[i];
        data_[i] = data_[j];
        data_[j] = tmp;
    }

    void sift_up(int i) {
        while (i > 0) {
            OP_INC; // comparacion de nivel en el arbol
            int parent = (i - 1) / 2;
            if (data_[i].key < data_[parent].key) {
                swap_nodes(i, parent);
                OP_INC; // swap efectivo
                i = parent;
            } else {
                break;
            }
        }
    }

    void sift_down(int i) {
        int n = (int)data_.size();
        while (true) {
            OP_INC; // iteracion de nivel en el arbol
            int smallest = i;
            int left = 2 * i + 1;
            int right = 2 * i + 2;

            if (left < n && data_[left].key < data_[smallest].key)
                smallest = left;
            if (right < n && data_[right].key < data_[smallest].key)
                smallest = right;

            if (smallest != i) {
                swap_nodes(i, smallest);
                OP_INC; // swap efectivo
                i = smallest;
            } else {
                break;
            }
        }
    }

  public:
    // Requires knowing max vertices N upfront for pos array
    BinaryHeap(int n) {
        pos_.assign(n, -1);
        data_.reserve(n);
    }
    
    // Fallback for older code that didn't pass n
    BinaryHeap() {}
    void reserve(int n) { pos_.assign(n, -1); data_.reserve(n); }

    void insert(int key, int vertex) {
        OP_INC; // operacion insert
        // Expand pos_ if needed
        if (vertex >= pos_.size()) { pos_.resize(vertex + 1, -1); }
        int i = data_.size();
        data_.push_back({key, vertex});
        pos_[vertex] = i;
        sift_up(i);
    }

    void decrease_key(int vertex, int new_key) {
        int i = pos_[vertex];
        if (i == -1) return; // Not in heap
        if (new_key < data_[i].key) {
            data_[i].key = new_key;
            sift_up(i);
        }
    }

    HeapEntry extract_min() {
        OP_INC; // operacion extract_min
        HeapEntry result = data_[0];
        pos_[result.vertex] = -1;
        
        data_[0] = data_.back();
        pos_[data_[0].vertex] = 0;
        data_.pop_back();
        
        if (!data_.empty()) {
            sift_down(0);
        }
        return result;
    }

    bool empty() const { return data_.empty(); }
    unsigned long long get_op_count() const { return OP_GET; }
    void reset_op_count() { OP_RESET; }
};

} // namespace binary_heap

#endif // BINARY_HEAP_HPP
