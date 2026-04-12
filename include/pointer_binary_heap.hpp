#ifndef POINTER_BINARY_HEAP_HPP
#define POINTER_BINARY_HEAP_HPP

#include <vector>
#include <iostream>

namespace pointer_binary_heap {

// Forzamos a que el SO reserve memoria suelta (alocamos dinamicamente)
struct HeapEntry {
    int key;
    int vertex;
};

// Heap identico al BinaryHeap manual, pero usamos un arreglo de punteros. 
// Esto destruye la Localidad Espacial y provoca "Cache Misses",
// replicando el peor escenario de estructuras basadas en punteros (como Soft Heap).
class PointerBinaryHeap {
  private:
    std::vector<HeapEntry*> data_;
    std::vector<int> pos_;

    void swap_nodes(int i, int j) {
        pos_[data_[i]->vertex] = j;
        pos_[data_[j]->vertex] = i;
        HeapEntry* tmp = data_[i];
        data_[i] = data_[j];
        data_[j] = tmp;
    }

    void sift_up(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (data_[i]->key < data_[parent]->key) {
                swap_nodes(i, parent);
                i = parent;
            } else {
                break;
            }
        }
    }

    void sift_down(int i) {
        int n = (int)data_.size();
        while (true) {
            int smallest = i;
            int left = 2 * i + 1;
            int right = 2 * i + 2;

            if (left < n && data_[left]->key < data_[smallest]->key)
                smallest = left;
            if (right < n && data_[right]->key < data_[smallest]->key)
                smallest = right;

            if (smallest != i) {
                swap_nodes(i, smallest);
                i = smallest;
            } else {
                break;
            }
        }
    }

  public:
    PointerBinaryHeap(int n) {
        pos_.assign(n, -1);
        data_.reserve(n);
    }
    
    // Destructor para limpiar memoria dinámica allocada individualmente
    ~PointerBinaryHeap() {
        for (HeapEntry* e : data_) {
            delete e;
        }
    }

    void insert(int key, int vertex) {
        if (vertex >= pos_.size()) { pos_.resize(vertex + 1, -1); }
        int i = data_.size();
        // ESTA ES LA CLAVE DEL SABOTAJE DE CACHE: 
        // Allocamos individualmente en un rincon suelto de la RAM para causar fragmentacion.
        HeapEntry* obj = new HeapEntry{key, vertex};
        data_.push_back(obj);
        pos_[vertex] = i;
        sift_up(i);
    }

    void decrease_key(int vertex, int new_key) {
        int i = pos_[vertex];
        if (i == -1) return; 
        if (new_key < data_[i]->key) {
            data_[i]->key = new_key;
            sift_up(i);
        }
    }

    HeapEntry extract_min() {
        HeapEntry* min_ptr = data_[0];
        HeapEntry result = *min_ptr; // copiar data real
        pos_[result.vertex] = -1;
        
        data_[0] = data_.back();
        if(data_.size() > 1) { // avoid out of bound for single element tree before pop
            pos_[data_[0]->vertex] = 0;
        }
        data_.pop_back();
        
        delete min_ptr; // liberar la basura en el heap global
        
        if (!data_.empty()) {
            sift_down(0);
        }
        return result;
    }

    bool empty() const { return data_.empty(); }
};

} // namespace pointer_binary_heap

#endif // POINTER_BINARY_HEAP_HPP
