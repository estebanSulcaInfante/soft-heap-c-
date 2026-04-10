#include "soft_heap.hpp"
#include <algorithm> // Para std::swap
#include <climits>   // Para INT_MAX (Infinito)
#include <cmath>

namespace soft_heap {

SoftHeap::SoftHeap(double error_rate)
    : error_rate(error_rate), r(ceil(log2(1 / error_rate)) + 5) {
    // Initialization
    // centinel
    head = new Head();
    head->next = head;
    head->prev = head;
    head->root = nullptr;
    head->suffix_min = head;
}

SoftHeap::~SoftHeap() {
    // Cleanup
}

void SoftHeap::insert(int key) {
    // Implementation body
}

int SoftHeap::extract_min() {
    // Implementation body
    return 0;
}

void SoftHeap::merge(SoftHeap &other) {
    // Implementation body
}

// Rellenar un nodo vacio "succionando" elementos de sus hijos.
Node *SoftHeap::sift(Node *node) {
    // 1. Caso base: Si es hoja, no hay hijos de donde succionar elementos.
    if (node->left == nullptr && node->right == nullptr) {
        // Un nodo hoja que se queda vacio simplemente se mantiene ahi o se
        // limpia. En implementaciones puras, a veces se destruye para liberar
        // memoria.
        return node;
    }

    // 2. Mantenimiento del Heap: El hijo izquierdo(porque me dio la gana)
    // siempre debe ser el que tiene el menor common_key. Esto asegura que al
    // "succionar", siempre tomamos los datos mas prioritarios.
    if (node->right != nullptr &&
        node->left->item->common_key > node->right->item->common_key) {
        std::swap(node->left, node->right);
    }

    // 3. Absorcion: El padre "roba" la lista completa de elementos del hijo
    // izquierdo.
    node->item->first = node->left->item->first;
    node->item->last = node->left->item->last;
    node->item->common_key = node->left->item->common_key;

    // Limpiamos el hijo izquierdo ya que nos entrego todos sus datos.
    node->left->item->first = nullptr;
    node->left->item->last = nullptr;
    node->left->item->common_key = INT_MAX; // Representa "vacio" o infinito

    // 4. LA CORRUPCION (El corazon del Soft Heap)
    // r es el entero calculado a partir del double error_rate
    if (node->right != nullptr && node->rank > this->r &&
        (node->rank % 2 == 1)) {

        // Concatenamos las listas: la del derecho se pega al final de la del
        // izquierdo (ahora en el padre) Esto es O(1)!
        node->item->last->next = node->right->item->first;
        node->item->last = node->right->item->last;

        // Corrupcion de la clave: El padre asume la clave mas alta de los
        // elementos que acaba de agrupar
        node->item->common_key = node->right->item->common_key;

        // Limpiamos el hijo derecho
        node->right->item->first = nullptr;
        node->right->item->last = nullptr;
        node->right->item->common_key = INT_MAX;
    }

    // 5. Recursividad: Rellenar los hijos que acabamos de vaciar
    // Si el izquierdo quedo vacio (siempre pasa por el paso 3), lo rellenamos.
    if (node->left->item->first == nullptr) {
        node->left = sift(node->left);
    }
    // Si el derecho quedo vacio (pasa si hubo corrupcion), lo rellenamos.
    if (node->right != nullptr && node->right->item->first == nullptr) {
        node->right = sift(node->right);
    }

    // Retornamos el nodo actual, ya rellenado y posiblemente corrompido
    return node;
}
} // namespace soft_heap
