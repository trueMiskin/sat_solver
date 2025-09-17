#ifndef HEAP_HPP
#define HEAP_HPP

#include <vector>

// Implementation of a heap with able to index elements in O(1)
template<class Comp>
class Heap {
    Comp     lt;       // The heap is a minimum-heap with respect to this comparator
    
    std::vector<int> heap;
    std::vector<int> indices;

    // Index "traversal" functions
    static int left  (int i) { return i*2+1; }
    static int right (int i) { return (i+1)*2; }
    static int parent(int i) { return (i-1) >> 1; }

    void _bubble_up(int index) {
        int value = heap[index];
        int curr_parent = parent(index);
        
        while (index != 0 && lt(value, heap[curr_parent])){
            heap[index] = heap[curr_parent];
            indices[heap[curr_parent]] = index;
            index  = curr_parent;
            curr_parent = parent(curr_parent);
        }
        heap[index] = value;
        indices[value] = index;
    }

    void _bubble_down(int index) {
        int value = heap[index];
        while (left(index) < heap.size()){
            int child = right(index) < heap.size() && lt(heap[right(index)], heap[left(index)]) ? right(index) : left(index);
            if (!lt(heap[child], value)) break;
            heap[index] = heap[child];
            indices[heap[index]] = index;
            index = child;
        }
        heap[index] = value;
        indices[value] = index;
    }

    public:
    Heap(int number_of_variables, Comp&& lt): lt(lt) {
        indices.resize(number_of_variables+1, -1);
    }

    int size() const { return heap.size(); }
    bool empty() const { return heap.size() == 0; }
    bool inHeap(int n) const { return n < indices.size() && indices[n] >= 0; }
    int operator[](int index) const { assert(index < heap.size()); return heap[index]; }

    void insert(int n){
        assert((!inHeap(n)) && "Value already in the heap");

        indices[n] = heap.size();
        heap.push_back(n);
        _bubble_up(indices[n]); 
    }

    void bubble_up(int n) {
        assert((inHeap(n)) && "Value is not in the heap");
        _bubble_up(indices[n]);
    }

    int remove_min(){
        int x = heap[0];
        heap[0] = heap.back();
        indices[heap[0]] = 0;
        indices[x] = -1;
        heap.pop_back();
        if (heap.size() > 1) _bubble_down(0);
        return x; 
    }

    void clear() 
    { 
        for (int i = 0; i < heap.size(); i++)
            indices[heap[i]] = -1;
        heap.clear(); 
    }
};

#endif