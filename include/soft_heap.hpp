#ifndef SOFT_HEAP_HPP
#define SOFT_HEAP_HPP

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
    int rank; // ¡Añadido! Vital para que el merge_sorted_lists sea rápido
    Head *next, *prev;
    Head *suffix_min; // O(1) Apunta al Head con menor common_key de aqui en
                      // adelante.
};

namespace soft_heap {

class SoftHeap {
  private: // Es buena práctica encapsular estos métodos internos
    double error_rate;
    int r;      // ¡Cambiado a int! El límite de rango debe ser entero.
    Head *head; // Tu centinela

    Node *combine(Node *node1, Node *node2);
    void update_suffix_min(Head *tail);
    Head *merge_sorted_lists(Head *list1, Head *list2);
    Node *sift(Node *node); // El sift es uso interno del heap, mejor privado.

  public:
    // El error_rate teóricamente debe estar entre 0 y 0.5 exclusivo.
    SoftHeap(double error_rate = 0.1);
    ~SoftHeap();

    // Core operations
    // ¡Actualizado! Dijkstra necesita saber el vértice que estás insertando.
    void insert(int key, int vertex);

    // ¡Actualizado! Dijkstra necesita recuperar TANTO la distancia como el
    // vértice. Retornar solo int te dejaría ciego sobre qué nodo del grafo
    // procesar.
    Element extract_min();

    void merge(SoftHeap &other);
};

} // namespace soft_heap

#endif // SOFT_HEAP_HPP