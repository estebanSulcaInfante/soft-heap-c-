#ifndef SOFT_HEAP_HPP
#define SOFT_HEAP_HPP

// TODO: Define the structures for the Soft Heap:
// 1. Node (containing item, list of elements, ckey)
// 2. Tree/Queue
// 3. Methods: MakeHeap, Insert, ExtractMin, Meld

struct Element {
    int key;
    int vertex;
    Element *next;
};

struct Item {
    int common_key; // La clave corrupta (la que ve el heap)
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
    Head *next, *prev;
    Head *suffix_min; //  O(1) Apunta al Head con menor common_key de aqui en
                      //  adelante.
};

namespace soft_heap {

class SoftHeap {
    double error_rate; // error rate
    double r;          // r = ceil(log2(1 / error_rate)) + 5
    Head *head;

  public:
    SoftHeap(double error_rate = 0.5);
    ~SoftHeap();

    // Core operations
    void insert(int key);
    int extract_min();
    void merge(SoftHeap &other);
    Node *sift(Node *node);
};

} // namespace soft_heap

#endif // SOFT_HEAP_HPP
