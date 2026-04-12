#ifndef SOFT_HEAP_CLEAN_HPP
#define SOFT_HEAP_CLEAN_HPP

#include <climits>

namespace soft_heap_clean {

// ============================================================
// Estructuras Puras del Soft Heap (Version Didactica)
// ============================================================

struct Element {
    int key;
    int vertex;
    Element *next;
};

struct Item {
    int common_key;
    Element *first;
    Element *last;
};

struct Node {
    int rank;
    Node *left, *right;
    Item *item;
};

struct Head {
    Node *root;
    int rank;
    Head *next, *prev;
    Head *suffix_min;
};

// ============================================================
// Soft Heap - Implementacion Teorica Standard
// Sin memory pools ni macros de profiling (Manejo clasico con new/delete)
// ============================================================
class SoftHeap {
  private:
    double error_rate;
    int r;
    Head *head; // centinela
    int size_;

    // Operaciones internas
    Node *combine(Node *node1, Node *node2);
    void update_suffix_min(Head *tail);
    Head *merge_sorted_lists(Head *list1, Head *list2);
    Node *sift(Node *node);
    void recycle_tree(Node *node);

  public:
    SoftHeap(double error_rate = 0.1);
    ~SoftHeap();

    void insert(int key, int vertex);
    Element extract_min();
    void merge(SoftHeap &other);
    
    bool empty() const { return size_ == 0; }
    int size() const { return size_; }

    // Accesos especiales para serializacion en Demo Visual
    Head* get_head() const { return head; }
    int get_r() const { return r; }
};

} // namespace soft_heap_clean

#endif // SOFT_HEAP_CLEAN_HPP
