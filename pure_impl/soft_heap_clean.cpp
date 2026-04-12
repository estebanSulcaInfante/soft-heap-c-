#include "soft_heap_clean.hpp"
#include <algorithm> // std::swap
#include <climits>   // INT_MAX
#include <cmath>     // ceil, log2

namespace soft_heap_clean {

// ============================================================
// Constructor / Destructor
// ============================================================
SoftHeap::SoftHeap(double error_rate)
    : error_rate(error_rate), r(std::ceil(std::log2(1 / error_rate)) + 5), size_(0) {
    // Centinela circular
    head = new Head{nullptr, -1, nullptr, nullptr, nullptr};
    head->next = head;
    head->prev = head;
    head->suffix_min = head;
}

SoftHeap::~SoftHeap() {
    // Romper la circularidad del centinela
    if (head) {
        Head *curr = head->next;
        head->next = nullptr;
        
        while (curr != nullptr) {
            Head *next_head = curr->next;
            recycle_tree(curr->root);
            delete curr;
            curr = next_head;
        }
        delete head;
        head = nullptr;
    }
}

// ============================================================
// Reciclar un sub-arbol completo y borrar memoria recursivamente
// ============================================================
void SoftHeap::recycle_tree(Node *node) {
    if (node == nullptr) return;

    recycle_tree(node->left);
    recycle_tree(node->right);

    // Liberar lista de elementos
    if (node->item != nullptr) {
        Element *e = node->item->first;
        while (e != nullptr) {
            Element *next_e = e->next;
            delete e;
            e = next_e;
        }
        delete node->item;
    }

    delete node;
}

// ============================================================
// Insert
// ============================================================
void SoftHeap::insert(int key, int vertex) {
    size_++;

    // Crear un arbol de un solo nodo usando asignacion dinamica estandar
    Element *e = new Element{key, vertex, nullptr};
    Item *it = new Item{key, e, e};
    Node *n = new Node{0, nullptr, nullptr, it};
    Head *h = new Head{n, 0, nullptr, nullptr, nullptr};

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
            delete next_h; // Liberar el head absorbido
        }
        next_h = curr->next;
    }

    // Restaurar circularidad
    this->head->next = mergedList;
    mergedList->prev = this->head;

    Head *tail = mergedList;
    while (tail->next != nullptr) {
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
    size_--;

    Head *min_head = this->head->next->suffix_min;
    Node *min_node = min_head->root;
    Item *min_item = min_node->item;

    // Extraer primer Element
    Element *e = min_item->first;
    Element result = {e->key, e->vertex, nullptr};

    min_item->first = e->next;
    if (min_item->first == nullptr) {
        min_item->last = nullptr;
    }
    delete e;

    // Si el Item quedo vacio, rellenar o podar
    if (min_item->first == nullptr) {
        if (min_node->left == nullptr && min_node->right == nullptr) {
            // Hoja vacia -> eliminar Head de la lista circular
            Head *prev_h = min_head->prev;
            Head *next_h = min_head->next;
            prev_h->next = next_h;
            next_h->prev = prev_h;

            delete min_node->item;
            delete min_node;
            delete min_head;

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
                delete min_head;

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
    Item *empty_item = new Item{INT_MAX, nullptr, nullptr};
    Node *z = new Node{node1->rank + 1, node1, node2, empty_item};
    return sift(z);
}

// ============================================================
// Update Suffix Min
// ============================================================
void SoftHeap::update_suffix_min(Head *tail) {
    Head *curr = tail;

    while (curr != this->head) {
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
    Head dummy{nullptr, 0, nullptr, nullptr, nullptr};
    Head *tail = &dummy;

    while (list1 != nullptr && list2 != nullptr) {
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
    if (node == nullptr) return nullptr;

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

    // LA CORRUPCION MAGICA DEL SOFT HEAP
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
        delete node->left->item;
        delete node->left;
        node->left = nullptr;
    } else {
        node->left = sift(node->left);
    }

    if (node->right != nullptr && node->right->item->first == nullptr) {
        if (node->right->left == nullptr && node->right->right == nullptr) {
            delete node->right->item;
            delete node->right;
            node->right = nullptr;
        } else {
            node->right = sift(node->right);
        }
    }

    return node;
}

// ============================================================
// Merge: unir dos SoftHeaps destructivamente
// ============================================================
void SoftHeap::merge(SoftHeap &other) {
    if (other.head->next == other.head) return;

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
            delete next; // Ya esta absorbido el head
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

    // Resetear el heap original
    other.head->next = other.head;
    other.head->prev = other.head;
    other.head->root = nullptr;
    other.head->suffix_min = other.head;
    other.head->rank = -1;
}

} // namespace soft_heap_clean
