#include "soft_heap.hpp"
#include <algorithm> // std::swap
#include <climits>   // INT_MAX
#include <cmath>     // ceil, log2

namespace soft_heap {

// ============================================================
// Factory helpers: pool allocation + initialization
// ============================================================
Element *SoftHeap::new_element(int key, int vertex) {
    Element *e = elem_pool.allocate();
    e->key = key;
    e->vertex = vertex;
    e->next = nullptr;
    return e;
}

Item *SoftHeap::new_item(int common_key, Element *first, Element *last) {
    Item *it = item_pool.allocate();
    it->common_key = common_key;
    it->first = first;
    it->last = last;
    return it;
}

Node *SoftHeap::new_node(int rank, Node *left, Node *right, Item *item) {
    Node *n = node_pool.allocate();
    n->rank = rank;
    n->left = left;
    n->right = right;
    n->item = item;
    return n;
}

Head *SoftHeap::new_head(Node *root, int rank) {
    Head *h = head_pool.allocate();
    h->root = root;
    h->rank = rank;
    h->next = nullptr;
    h->prev = nullptr;
    h->suffix_min = nullptr;
    return h;
}

// ============================================================
// Constructor / Destructor
// ============================================================
SoftHeap::SoftHeap(double error_rate)
    : error_rate(error_rate), r(ceil(log2(1 / error_rate)) + 5), size_(0) {
    // Centinela
    head = head_pool.allocate();
    head->next = head;
    head->prev = head;
    head->root = nullptr;
    head->suffix_min = head;
    head->rank = -1;
}

SoftHeap::~SoftHeap() {
    // Los pools se destruyen automaticamente y liberan toda la memoria
    // de golpe. No necesitamos recorrer arboles ni listas.
}

// ============================================================
// Reciclar (devolver al pool) un sub-arbol completo
// ============================================================
void SoftHeap::recycle_tree(Node *node) {
    if (node == nullptr)
        return;

    recycle_tree(node->left);
    recycle_tree(node->right);

    // Reciclar Elements del Item
    if (node->item != nullptr) {
        Element *e = node->item->first;
        while (e != nullptr) {
            Element *next_e = e->next;
            elem_pool.deallocate(e);
            e = next_e;
        }
        item_pool.deallocate(node->item);
    }

    node_pool.deallocate(node);
}

// ============================================================
// Insert
// ============================================================
void SoftHeap::insert(int key, int vertex) {
    OP_INC; // operacion insert
    size_++;

    // Crear un arbol de un solo nodo
    Element *e = new_element(key, vertex);
    Item *it = new_item(key, e, e);
    Node *n = new_node(0, nullptr, nullptr, it);
    Head *h = new_head(n, 0);

    // Romper circularidad temporalmente
    Head *list1_start = this->head->next;
    if (list1_start != this->head) {
        this->head->prev->next = nullptr;
    } else {
        list1_start = nullptr;
    }

    h->next = nullptr;
    h->prev = nullptr;

    Head *mergedList = merge_sorted_lists(list1_start, h);

    // Consolidar
    Head *curr = mergedList;
    Head *next_h = curr->next;

    while (next_h != nullptr) {
        OP_INC; // iteracion de consolidacion
        if (curr->rank != next_h->rank ||
            (next_h->next != nullptr && next_h->next->rank == curr->rank)) {
            curr = next_h;
        } else {
            Node *combined_root = combine(curr->root, next_h->root);
            curr->root = combined_root;
            curr->rank = combined_root->rank;
            curr->next = next_h->next;
            if (next_h->next != nullptr) {
                next_h->next->prev = curr;
            }
            head_pool.deallocate(next_h);
        }
        next_h = curr->next;
    }

    // Restaurar circularidad
    this->head->next = mergedList;
    mergedList->prev = this->head;

    Head *tail = mergedList;
    while (tail->next != nullptr) {
        OP_INC; // recorrido a tail
        tail = tail->next;
    }
    tail->next = this->head;
    this->head->prev = tail;

    update_suffix_min(tail);
}

// ============================================================
// Extract Min
// ============================================================
Element SoftHeap::extract_min() {
    OP_INC; // operacion extract_min
    size_--;

    Head *min_head = this->head->next->suffix_min;
    Node *min_node = min_head->root;
    Item *min_item = min_node->item;

    // Extraer primer Element
    Element *e = min_item->first;
    Element result;
    result.key = e->key;
    result.vertex = e->vertex;
    result.next = nullptr;

    min_item->first = e->next;
    if (min_item->first == nullptr) {
        min_item->last = nullptr;
    }
    elem_pool.deallocate(e);

    // Si el Item quedo vacio, rellenar o podar
    if (min_item->first == nullptr) {
        if (min_node->left == nullptr && min_node->right == nullptr) {
            // Hoja vacia -> eliminar Head de la lista circular
            Head *prev_h = min_head->prev;
            Head *next_h = min_head->next;
            prev_h->next = next_h;
            next_h->prev = prev_h;

            item_pool.deallocate(min_node->item);
            node_pool.deallocate(min_node);
            head_pool.deallocate(min_head);

            if (this->head->next == this->head) {
                return result;
            }

            Head *tail = this->head->prev;
            update_suffix_min(tail);
        } else {
            // No es hoja: rellenar con sift
            min_head->root = sift(min_node);

            if (min_head->root->item->first == nullptr) {
                Head *prev_h = min_head->prev;
                Head *next_h = min_head->next;
                prev_h->next = next_h;
                next_h->prev = prev_h;

                recycle_tree(min_head->root);
                head_pool.deallocate(min_head);

                if (this->head->next == this->head) {
                    return result;
                }
            }

            Head *tail = this->head->prev;
            update_suffix_min(tail);
        }
    }

    return result;
}

// ============================================================
// Combine: unir dos arboles del mismo rango
// ============================================================
Node *SoftHeap::combine(Node *node1, Node *node2) {
    OP_INC; // operacion combine
    Item *empty_item = new_item(INT_MAX, nullptr, nullptr);
    Node *z = new_node(node1->rank + 1, node1, node2, empty_item);
    return sift(z);
}

// ============================================================
// Update Suffix Min
// ============================================================
void SoftHeap::update_suffix_min(Head *tail) {
    Head *curr = tail;

    while (curr != this->head) {
        OP_INC; // iteracion suffix_min
        if (curr->next == this->head) {
            curr->suffix_min = curr;
        } else {
            if (curr->root->item->common_key <=
                curr->next->suffix_min->root->item->common_key) {
                curr->suffix_min = curr;
            } else {
                curr->suffix_min = curr->next->suffix_min;
            }
        }
        curr = curr->prev;
    }
}

// ============================================================
// Merge Sorted Lists
// ============================================================
Head *SoftHeap::merge_sorted_lists(Head *list1, Head *list2) {
    Head dummy;
    dummy.next = nullptr;
    Head *tail = &dummy;

    while (list1 != nullptr && list2 != nullptr) {
        OP_INC; // iteracion merge_sorted
        if (list1->rank <= list2->rank) {
            tail->next = list1;
            list1->prev = tail;
            list1 = list1->next;
        } else {
            tail->next = list2;
            list2->prev = tail;
            list2 = list2->next;
        }
        tail = tail->next;
    }

    if (list1 != nullptr) {
        tail->next = list1;
        list1->prev = tail;
    } else if (list2 != nullptr) {
        tail->next = list2;
        list2->prev = tail;
    }

    Head *merged_start = dummy.next;
    if (merged_start != nullptr) {
        merged_start->prev = nullptr;
    }

    return merged_start;
}

// ============================================================
// Sift: succionar elementos de hijos hacia el padre
// ============================================================
Node *SoftHeap::sift(Node *node) {
    OP_INC; // llamada recursiva sift
    if (node == nullptr)
        return nullptr;

    // Caso base: hoja
    if (node->left == nullptr && node->right == nullptr) {
        return node;
    }

    // Si solo tiene hijo derecho, moverlo a la izquierda
    if (node->left == nullptr) {
        node->left = node->right;
        node->right = nullptr;
    }

    // Si ambos hijos existen, el izquierdo debe tener menor common_key
    if (node->left != nullptr && node->right != nullptr) {
        if (node->left->item->common_key > node->right->item->common_key) {
            std::swap(node->left, node->right);
        }
    }

    // Absorcion: robar la lista del hijo izquierdo
    node->item->first = node->left->item->first;
    node->item->last = node->left->item->last;
    node->item->common_key = node->left->item->common_key;

    // Limpiar el hijo izquierdo
    node->left->item->first = nullptr;
    node->left->item->last = nullptr;
    node->left->item->common_key = INT_MAX;

    // LA CORRUPCION
    if (node->right != nullptr && node->rank > this->r &&
        (node->rank % 2 == 1)) {

        node->item->last->next = node->right->item->first;
        node->item->last = node->right->item->last;
        node->item->common_key = node->right->item->common_key;

        node->right->item->first = nullptr;
        node->right->item->last = nullptr;
        node->right->item->common_key = INT_MAX;
    }

    // Podar o rellenar hijos vaciados
    if (node->left->left == nullptr && node->left->right == nullptr) {
        // Hoja vacia -> podar y reciclar
        item_pool.deallocate(node->left->item);
        node_pool.deallocate(node->left);
        node->left = nullptr;
    } else {
        node->left = sift(node->left);
    }

    if (node->right != nullptr && node->right->item->first == nullptr) {
        if (node->right->left == nullptr && node->right->right == nullptr) {
            item_pool.deallocate(node->right->item);
            node_pool.deallocate(node->right);
            node->right = nullptr;
        } else {
            node->right = sift(node->right);
        }
    }

    return node;
}

// ============================================================
// Merge: unir dos SoftHeaps
// ============================================================
void SoftHeap::merge(SoftHeap &other) {
    if (other.head->next == other.head)
        return;

    Head *list1 = this->head->next;
    Head *list2 = other.head->next;

    this->head->prev->next = nullptr;
    other.head->prev->next = nullptr;

    Head *mergedList = merge_sorted_lists(list1, list2);

    Head *prev = nullptr;
    Head *curr = mergedList;
    Head *next = curr->next;

    while (next != nullptr) {
        if (curr->rank != next->rank ||
            (next->next != nullptr && next->next->rank == curr->rank)) {
            prev = curr;
            curr = next;
        } else {
            Node *combined_root = combine(curr->root, next->root);
            curr->root = combined_root;
            curr->rank = combined_root->rank;
            curr->next = next->next;
            if (next->next != nullptr) {
                next->next->prev = curr;
            }
            head_pool.deallocate(next);
        }
        next = curr->next;
    }

    this->head->next = mergedList;
    mergedList->prev = this->head;

    Head *tail = mergedList;
    while (tail->next != nullptr) {
        tail = tail->next;
    }
    tail->next = this->head;
    this->head->prev = tail;

    update_suffix_min(tail);
    
    this->size_ += other.size_;
    other.size_ = 0;

    // Robar recursos del pool de other para evitar Dangling Pointers al ser destruida
    this->elem_pool.splice(other.elem_pool);
    this->item_pool.splice(other.item_pool);
    this->node_pool.splice(other.node_pool);
    this->head_pool.splice(other.head_pool);

    // Re-generar un head centinela limpio para other desde su pool ahora vacío
    other.head = other.head_pool.allocate();
    other.head->next = other.head;
    other.head->prev = other.head;
    other.head->root = nullptr;
    other.head->suffix_min = other.head;
    other.head->rank = -1;
}

} // namespace soft_heap
