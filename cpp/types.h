#ifndef H_TYPES
#define H_TYPES

#include <stdio.h>
#include <assert.h>
#include <new>
#include "misc.h"


//===================== Lit ===================== 
class Lit
{
    int x;
public:
    Lit(void) {}
    explicit Lit(Var v, bool sign = false) : x((v << 1) + sign) {}

    friend Lit operator~(Lit p) { Lit q; q.x = p.x ^ 1; return q; }
    friend bool sign(Lit p) { return p.x & 1; }
    friend Var var(Lit p) { return p.x >> 1; }
    friend int index(Lit p) { return p.x; }
    friend Lit toLit(int i) { Lit p; p.x = i; return p; }
    
    bool operator==(Lit p) const { return x == p.x; }
    bool operator!=(Lit p) const { return x != p.x; }
    bool operator<(Lit p) const { return x < p.x; }
};

const Lit lit_undef(var_Undef, false);
const Lit lit_error(var_Undef, true);

//===============================================

//==================== lbool ====================
class lbool {
    unsigned char value;
    explicit lbool(int v) : value(v) {}
public:
    lbool() : value(0) {}
    lbool(bool x) : value((int)x*2 - 1) {}
    int toInt(void) const { return value; }

    bool operator==(const lbool other) { return other.value == this->value; }
    bool operator!=(const lbool other) { return other.value != this->value; }
    lbool operator~() { return lbool(-value); }

    friend int toInt(lbool l);
    friend lbool toLbool(int v);
};
inline int   toInt  (lbool l) { return l.toInt(); }
inline lbool toLbool(int   v) { return lbool(v);  }


const lbool l_True = toLbool(1);
const lbool l_False = toLbool(-1);
const lbool l_Undef = toLbool(0);

//===============================================

//===================== Vec =====================
template <class T> class Vec {
    T* data;
    int _size;
    int cap;

    void grow(int min_cap) {
        if (min_cap <= cap) return;
        if (cap == 0) {
            cap = min_cap >= 2 ? min_cap : 2;
        } else {
            do {
                cap = (cap * 3 + 1) >> 1;
            } while (cap < min_cap);
        } 
        data = xrealloc(data, cap);
    }

public:
    Vec() : data(NULL), _size(0), cap(0) {}
    Vec(int size) : data(NULL), _size(size), cap(size) {}
    Vec(int size, T pad) : data(NULL), _size(size), cap(size) {}
    Vec(T* array, int size) : data(array), _size(size), cap(size) { }
    ~Vec(void) { clear(true); }

    // Ownership of underlying array:
    T* release(void) { 
        T* ret = data; 
        data = NULL; 
        _size = 0; 
        cap = 0; 
        return ret; 
    }
    operator T* () { return data; }
    operator const T* () const { return data; }

    int size() const { return _size; }
    void shrink(int num_elems) {
        for (int i = 0; i < num_elems; i++) {
            data[--_size].~T();
        }
    }
    void pop() { data[--_size].~T(); }
    void growTo(int size) {
        if (_size > size) return;
        grow(size);
        for (int i = _size; i < size; i++) {
            new (&data[i]) T();
        }
        _size = size;
    }
    void growTo(int size, const T& pad) {
        if (_size > size) return;
        grow(size);
        for (int i = _size; i < size; i++) {
            new (&data[i]) T(pad);
        }
        _size = size;
    }
    void clear(bool free = false) {
        if (data == NULL) return;
        for (int i = 0; i < _size; i++) {
            data[i].~T();
        }
        _size = 0;
        if (free) {
            xfree(data);
            data = NULL;
            cap = 0;
        }
    }

    void push() {
        if (cap <= _size) growTo(_size + 1);
        new (&data[_size++]) T(); 
    }
    void push(const T elem) {
        if (cap <= _size) growTo(_size + 1);
        new (&data[_size]) T(elem);
        _size++;
    }
    const T& last() const {
        return data[_size - 1];
    }
    T& last() {
        return data[_size - 1];
    }

    const T& operator[](int index) const {
        return data[index];
    }
    T& operator[](int index) {
        return data[index];
    }

    void copyTo(Vec<T>& copy) const {
        copy.clear();
        copy.growTo(_size);
        for (int i = 0; i < _size; i++) {
            new (&copy.data[i]) T(data[i]);
        }
    }
    void moveTo(Vec<T>& dest) {
        dest.clear();
        dest.data = data;
        dest._size = _size;
        dest.cap = cap;
        data = NULL;
        _size = 0;
        cap = 0;
    }
};
//===============================================

//==================== Queue ====================
template <class T>
class Queue {
    Vec<T> data;
    int first;
public:
    Queue() : first(0) {}

    void insert(T elem) {
        data.push(elem);
    }
    T dequeue() {
        return data[first++];
    }
    void clear() {
        data.clear();
        first = 0;
    }
    int size() {
        return data.size() - first;
    }

    bool has(T x) {
        for (int i = first; i < data.size(); i++) {
            if (data[i] == x) return true;
        }
        return false;
    }
};
//===============================================

//==================== Heap =====================
static inline int left(int i) { return i * 2; }
static inline int right(int i) {return i * 2 + 1; }
static inline int parent(int i) {return i / 2; }

// heap of integers. C is the comparator
template <class C>
class Heap {
    C comp;
    Vec<int> heap;
    Vec<int> indices;

    inline void propagateUp(int i) {
        int x = heap[i];
        while (parent(i) != 0 && comp(x, heap[parent(i)])) {
            heap[i] = heap[parent(i)];
            indices[heap[i]] = i;
            i = parent(i);
        }
        heap[i] = x;
        indices[x] = i;
    }
    inline void propagateDown(int i) {
        int x = heap[i];
        while (left(i) < heap.size()) {
            int max_child = right(i) < heap.size() && comp(heap[right(i)], heap[left(i)]) ? right(i) : left(i);
            if (!comp(heap[max_child], x)) break;
            heap[i] = heap[max_child];
            indices[heap[i]] = i;
            i = max_child;
        }
        heap[i] = x;
        indices[x] = i;
    }
    bool ok(int n) {
        return n >= 0 && n < (int)indices.size();
    }

public:
    Heap(C c) : comp(c) { heap.push(-1); }
    
    void setBounds(int size) {
        assert(size >= 0);
        indices.growTo(size, 0);
    }

    bool inHeap(int n) {
        assert(ok(n));
        return indices[n] != 0;
    }

    void increase(int n) {
        assert(ok(n));
        assert(inHeap(n));
        propagateUp(indices[n]);
    }

    bool empty() {
        return heap.size() == 1;
    }

    void insert(int n) {
        assert(ok(n));
        indices[n] = heap.size();
        heap.push(n);
        propagateUp(heap.size());
    }

    int getMin() {
        int min = heap[1];
        heap[1] = heap.last();
        indices[heap[1]] = 1;
        indices[min] = 0;
        heap.pop();
        if (heap.size() > 1)
            propagateDown(1);
        return min;
    }

    // test if the heap is realy a heap
    bool heapProperty() { return heapProperty(1); }
    bool heapProperty(int i) {
        return (size_t)i >= heap.size() ||
        ((parent(i) == 0 || !comp(heap[i], heap[parent(i)])) &&
        heapProperty(left(i)) && heapProperty(right(i)));
    }
};
//===============================================



//=================== VarOrder ==================
struct VarOrderComp {
    const Vec<double>& activity;
    bool operator()(Var x, Var y) {
        return activity[x] > activity[y];
    }
    VarOrderComp(const Vec<double>& act) : activity(act) {}
};

class VarOrder {
    Heap<VarOrderComp> heap;
    Vec<lbool>& assignment;
    Vec<double>& activity;
    double random_seed;

public:
    VarOrder(Vec<lbool>& assign, Vec<double>& act) : heap(VarOrderComp(act)), assignment(assign), activity(act), random_seed(50275738) {}

    inline void newVar() {
        heap.setBounds(assignment.size());
        heap.insert(assignment.size() - 1);
    }
    inline void update(Var x) {
        if (heap.inHeap(x))
            heap.increase(x);
    }
    inline void undo(Var x) {
        if (!heap.inHeap(x))
            heap.insert(x);
    }
    inline Var select(double random_freq = .0) {
        if (drand(random_seed) < random_freq) {
                int decision = irand(random_seed, assignment.size());
                if (assignment[decision] == l_Undef)
                    return decision;
        }

        while (!heap.empty()) {
            int decision = heap.getMin();
            if (assignment[decision] == l_Undef)
                return decision;
        }
        return var_Undef;
    }
};

//===============================================


#endif
