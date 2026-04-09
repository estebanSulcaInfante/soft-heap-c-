#ifndef SOFT_HEAP_HPP
#define SOFT_HEAP_HPP

// TODO: Define the structures for the Soft Heap:
// 1. Node (containing item, list of elements, ckey)
// 2. Tree/Queue
// 3. Methods: MakeHeap, Insert, ExtractMin, Meld

namespace soft_heap {

class SoftHeap {
public:
    SoftHeap(double error_rate = 0.5);
    ~SoftHeap();

    // Core operations
    void insert(int key);
    int extract_min();
    // void meld(SoftHeap& other);
    
private:
    double r; // error rate
    // internal structures...
};

} // namespace soft_heap

#endif // SOFT_HEAP_HPP
