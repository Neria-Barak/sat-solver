typedef int Var;
#define var_Undef (-1)

//===================== Lit ===================== 
class Lit
{
    int x;
public:
    Lit(void) {}
    explicit Lit(Var v, bool sign = false) : x(v << 1 + sign) {}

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

    inline friend int toInt(lbool l) { return l.value; }
    inline friend lbool toLbool(int v) { return lbool(v); }
};

const lbool l_True = toLbool(1);
const lbool l_False = toLbool(-1);
const lbool l_Undef = toLbool(0);

//===============================================

//===================== Vec =====================
template <class T> class Vec {
    T* data;
    unsigned int size;
    unsigned int cap;

    void grow(int min_cap) {
        if (min_cap <= cap) return;
        if (cap == 0) {
            cap = min_cap >= 2 ? min_cap : 2;
        } else {
            do {
                cap = (cap * 3 + 1) >> 1;
            } while (cap < min_cap)
        } 
        data = xrealloc(data, cap);
    }

public:
    Vec() : data(NULL), size(0), cap(0) {}
    Vec(unsigned int size) : data(NULL), size(size), cap(size) {}
    Vec(unsigned int size, T pad) : data(NULL), size(size), cap(size) {}

    unsigned int size() const { return size; }
    void shrink(int num_elems) {
        for (int i = 0; i < num_elems; i++) {
            data[--size].~T();
        }
    }
    void pop() { data[--size].~T(); }
    void growTo(int size) {
        if (this->size > size) return;
        grow(size);
        for (int i = this->size; i < size; i++) {
            new (&data[i]) T();
        }
        this->size = size;
    }
    void growTo(int size, const T& pad) {
        if (this->size > size) return;
        grow(size);
        for (int i = this->size; i < size; i++) {
            new (&data[i]) T(pad);
        }
        this->size = size;
    }
    void clear(bool free) {
        if (data == NULL) return;
        for (int i = 0; i < size; i++) {
            data[i].~T();
        }
        size = 0;
        if (free) {
            xfree(data);
            data = NULL;
            cap = 0;
        }
    }

    void push() {
        if (cap <= size) growTo(size + 1);
        new (&data[size++]) T(); 
    }
    void push(T elem) {
        if (cap <= size) growTo(size + 1);
        new (&data[size++]) T(elem);
    }
    const T& last() const {
        return data[size - 1];
    }
    T& last() {
        return data[size - 1];
    }

    const T& operator[](int index) const {
        return data[index];
    }
    T& operator[](int index) {
        return data[index];
    }

    void copyTo(Vec<T>& copy) {
        copy.clear();
        copy.growTo(size);
        for (int i = 0; i < size; i++) {
            new (&copy.data[i]) T(data[i]);
        }
    }
    void moveTo(Vec<T>& dest) {
        dest.clear();
        dest.data = data;
        dest.size = size;
        dest.cap = cap;
        data = NULL;
        size = 0;
        cap = 0;
    }
};
//===============================================

//==================== Queue ====================
template <class T>
class Queue {
    Vec<T> data;
    unsigned int first;
public:
    Queue() : size(0) {}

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
    unsigned int size() {
        return data.size() - first;
    }

    bool has(T x) {
        for (int i = first; i < data.size(); i++) {
            if (data[i] == x) return True;
        }
        return false;
    }
};
//===============================================






