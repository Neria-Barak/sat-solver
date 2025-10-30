#ifndef H_CONSTRAINTS
#define H_CONSTRAINTS


#include "types.h"
#include "sort.h"

class Solver;

class Constraint {
public:
    virtual void remove(Solver& s) = 0;
    virtual bool propagate(Solver& s, Lit p) = 0;
    virtual bool simplify(Solver& s) { return false; }
    virtual void undo(Solver& s, Lit p) {}
    virtual void calcReason(Solver& s, Lit p, Vec<Lit>& out_reason) = 0;
};

class Clause : public Constraint {
    int size_learnt;
    Lit data[];

    int size() const { return size_learnt >> 1; }
    bool learnt() const { return (bool)(size_learnt & 1); }
    
public:
    static bool clause_new(Solver& s, const Vec<Lit>& ps_, bool learnt, Clause*& out_clause);

    float& activity() const { return *(float*)(&data[size()]); }
    
    // learnt clauses only
    bool locked(Solver& s);

    void remove(Solver& s);

    // only called at top level with empty propagation queue
    bool simplify(Solver& s);

    bool propagate(Solver& s, Lit p);

    void calcReason(Solver& s, Lit p, Vec<Lit>& out_reason);
};

#endif