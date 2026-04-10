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
    // Cleanup`
}

void SoftHeap::insert(int key, int vertex) {
    // Implementation body
}

Element SoftHeap::extract_min() {
    // Implementation body
    return Element();
}

Node *SoftHeap::combine(Node *node1, Node *node2) {
    // 1. Crear el nuevo nodo raíz para el árbol combinado
    Node *z = new Node();

    // 2. El nuevo rango es el rango de los hijos + 1
    // (Asumimos por diseño que node1->rank == node2->rank)
    z->rank = node1->rank + 1;

    // 3. Asignar los hijos
    z->left = node1;
    z->right = node2;

    // 4. Preparar el "Saco" (Item) vacío para este nuevo nodo
    z->item = new Item();
    z->item->first = nullptr;
    z->item->last = nullptr;
    z->item->common_key = INT_MAX; // Listo para ser rellenado

    // 5. ¡El toque mágico del Soft Heap!
    // Como el padre está vacío, obligamos a que succione datos de sus nuevos
    // hijos. Aquí es donde el sift podría evaluar la condición de corrupción
    // debido al nuevo rango.
    return sift(z);
}
void SoftHeap::update_suffix_min(Head *tail) {
    Head *curr = tail;

    while (curr != this->head) { // Detenerse en el centinela
        if (curr->next == this->head) {
            // Si es el último nodo real, su suffix_min es él mismo
            curr->suffix_min = curr;
        } else {
            // Compara su propia raíz con el suffix_min del siguiente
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

// Función auxiliar
Head *SoftHeap::merge_sorted_lists(Head *list1, Head *list2) {
    // Usamos un Head dummy estático para anclar el inicio de la nueva lista.
    // Esto nos ahorra hacer ifs para ver quién es el primer elemento.
    Head dummy;
    dummy.next = nullptr;
    Head *tail = &dummy;

    // Mientras ambas listas tengan elementos
    while (list1 != nullptr && list2 != nullptr) {
        if (list1->rank <= list2->rank) {
            tail->next = list1;
            list1->prev = tail; // Doble enlace
            list1 = list1->next;
        } else {
            tail->next = list2;
            list2->prev = tail; // Doble enlace
            list2 = list2->next;
        }
        tail = tail->next;
    }

    // Si list1 se vació pero list2 aún tiene elementos (o viceversa)
    if (list1 != nullptr) {
        tail->next = list1;
        list1->prev = tail;
    } else if (list2 != nullptr) {
        tail->next = list2;
        list2->prev = tail;
    }

    // El verdadero inicio de la lista está después del dummy
    Head *merged_start = dummy.next;

    // Limpiamos el puntero prev del primer elemento real para que no apunte al
    // dummy local
    if (merged_start != nullptr) {
        merged_start->prev = nullptr;
    }

    return merged_start;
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

void SoftHeap::merge(SoftHeap &other) {
    // 1. Si el otro heap está vacío, no hacemos nada.
    if (other.head->next == other.head)
        return;

    // --- PASO 1: ENTRELAZAR ---
    // Imagina una función auxiliar que toma las dos listas (ignorando los
    // centinelas) y devuelve el primer Head de una lista ordenada por rango.
    Head *list1 = this->head->next;
    Head *list2 = other.head->next;

    // Romper la circularidad temporalmente para facilitar el recorrido
    this->head->prev->next = nullptr;
    other.head->prev->next = nullptr;

    Head *mergedList =
        merge_sorted_lists(list1, list2); // Función auxiliar clásica de listas

    // --- PASO 2: CONSOLIDAR (La Suma) ---
    Head *prev = nullptr;
    Head *curr = mergedList;
    Head *next = curr->next;

    while (next != nullptr) {
        // Casos donde NO consolidamos (avanzamos punteros)
        if (curr->rank != next->rank ||
            (next->next != nullptr && next->next->rank == curr->rank)) {
            prev = curr;
            curr = next;
        }
        // Caso donde SÍ consolidamos (mismo rango)
        else {
            // ¡Aquí entra la magia de tu función combine!
            Node *combined_root = combine(curr->root, next->root);

            // Reutilizamos el Head 'curr' para guardar el nuevo árbol
            curr->root = combined_root;
            curr->rank = combined_root->rank;

            // Eliminamos el 'next' de la lista porque fue absorbido
            curr->next = next->next;
            if (next->next != nullptr) {
                next->next->prev = curr;
            }
            delete next; // Liberamos el Head que ya no se usa
        }
        next = curr->next;
    }

    // --- PASO 3: RESTAURAR CIRCULARIDAD Y SUFFIX_MIN ---
    // Volvemos a conectar la mergedList ya consolidada a nuestro centinela
    this->head->next = mergedList;
    mergedList->prev = this->head;

    Head *tail = mergedList;
    while (tail->next != nullptr) {
        tail = tail->next;
    }
    tail->next = this->head;
    this->head->prev = tail;

    // Recalcular los suffix_min desde la cola hacia la cabeza
    update_suffix_min(tail);

    // Vaciamos el otro heap para evitar punteros colgantes (Dangling pointers)
    other.head->next = other.head;
    other.head->prev = other.head;
}
} // namespace soft_heap
