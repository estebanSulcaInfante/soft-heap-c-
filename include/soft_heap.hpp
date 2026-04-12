#ifndef SOFT_HEAP_HPP
#define SOFT_HEAP_HPP

#include <cstdlib>
#include "op_counter.hpp"

// ============================================================
// Pool Allocator: Elimina overhead de new/delete individuales.
// Asigna bloques de BLOCK_SIZE objetos de golpe y recicla
// objetos liberados via free-list. O(1) alloc/dealloc.
// ============================================================
template <typename T, int BLOCK_SIZE = 2048> class PoolAllocator {
    struct Block {
        T data[BLOCK_SIZE];
        Block *next;
    };

    Block *blocks_;
    T *free_list_;
    int cursor_; // proximo slot libre en el bloque actual

  public:
    PoolAllocator() : blocks_(nullptr), free_list_(nullptr), cursor_(BLOCK_SIZE) {}

    ~PoolAllocator() {
        Block *b = blocks_;
        while (b) {
            Block *next = b->next;
            std::free(b);
            b = next;
        }
    }

    T *allocate() {
        // 1. Si hay objetos reciclados, reusar
        if (free_list_) {
            T *obj = free_list_;
            free_list_ = *reinterpret_cast<T **>(free_list_);
            return obj;
        }
        // 2. Si el bloque actual se lleno, crear uno nuevo
        if (cursor_ >= BLOCK_SIZE) {
            Block *b =
                static_cast<Block *>(std::malloc(sizeof(Block)));
            b->next = blocks_;
            blocks_ = b;
            cursor_ = 0;
        }
        return &blocks_->data[cursor_++];
    }

    void deallocate(T *obj) {
        // Insertar al inicio de la free-list
        *reinterpret_cast<T **>(obj) = free_list_;
        free_list_ = obj;
    }

    void splice(PoolAllocator &other) {
        if (!other.blocks_ && !other.free_list_) return; // Nada que robar

        // 1. Unir la lista enlazada de bloques
        if (!blocks_) {
            blocks_ = other.blocks_;
        } else if (other.blocks_) {
            Block *tail = blocks_;
            while (tail->next) {
                tail = tail->next;
            }
            tail->next = other.blocks_;
        }
        other.blocks_ = nullptr;
        // Forzar a que other.allocate() pida un bloque nuevo si se vuelve a usar
        other.cursor_ = BLOCK_SIZE;

        // 2. Unir las free-lists
        if (!free_list_) {
            free_list_ = other.free_list_;
        } else if (other.free_list_) {
            T *tail = free_list_;
            while (*reinterpret_cast<T **>(tail)) {
                tail = *reinterpret_cast<T **>(tail);
            }
            *reinterpret_cast<T **>(tail) = other.free_list_;
        }
        other.free_list_ = nullptr;
    }
};

// ============================================================
// Estructuras del Soft Heap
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
// Soft Heap
// ============================================================
namespace soft_heap {

class SoftHeap {
  private:
    double error_rate;
    int r;
    Head *head; // centinela
    int size_;
    OP_COUNT_DECL

    // Memory pools - una por tipo de objeto
    PoolAllocator<Element, 4096> elem_pool;
    PoolAllocator<Item, 2048> item_pool;
    PoolAllocator<Node, 2048> node_pool;
    PoolAllocator<Head, 512> head_pool;

    // Helpers de pool
    Element *new_element(int key, int vertex);
    Item *new_item(int common_key, Element *first, Element *last);
    Node *new_node(int rank, Node *left, Node *right, Item *item);
    Head *new_head(Node *root, int rank);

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
    unsigned long long get_op_count() const { return OP_GET; }
    void reset_op_count() { OP_RESET; }
};

} // namespace soft_heap

#endif // SOFT_HEAP_HPP