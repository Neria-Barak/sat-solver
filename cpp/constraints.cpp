#include <iostream>
#include "solver.h"
#include "constraints.h"

using namespace std;

void removeWatch(Vec<Constraint*>& watches, Constraint* elem) {
    int j = 0;
    for (; watches[j] != elem; j++) assert(j < watches.size());
    for (; j < watches.size() - 1; j++) watches[j] = watches[j+1];
    watches.pop();
}

bool Clause::clause_new(Solver& s, const Vec<Lit>& ps_, bool learnt, Clause*& out_clause) {
    out_clause = NULL;
    Vec<Lit> qs;
    
    if (!learnt) {
        ps_.copyTo(qs);

        for (int i = 0; i < qs.size(); i++) {
            if (s.value(qs[i]) == l_True) return true;
            if (s.value(qs[i]) == l_False) {
                qs[i] = qs.last();
                qs.pop();
            } else {
                i++;
            }
        }

        sortUnique(qs);
        for (int i = 0; i < qs.size() - 1; i++) {
            if (qs[i] == ~qs[i+1]) return true;
        }
    }

    const Vec<Lit>& ps = qs;

    if (ps.size() == 0) {
        return false;
    } else if (ps.size() == 1) {
        return s.enqueue(ps[0]);
    } else {
        void* mem = xmalloc<char>((size_t)(sizeof(Clause) + sizeof(Lit) * (ps.size() + (int)learnt)));
        Clause* c = new (mem) Clause;
        c->size_learnt = (ps.size() << 1) | (int)learnt;

        for (int i = 0; i < ps.size(); i++) c->data[i] = ps[i];
        if (learnt) c->activity() = 0.0;

        if (learnt) {
            int max_i = 1;
            int max_level = s.level[var(ps[1])];
            for (int i = 2; i < c->size(); i++) {
                if (s.level[var(ps[i])] > max_level) {
                    max_level = s.level[var(ps[i])];
                    max_i = i;
                }
            }
            c->data[1] = ps[max_i];
            c->data[max_i] = ps[1];

            s.clauseBumpActivity(c);
            // for (int i = 0; i < c->size(); i++) {
            //     s.varBumpActivity(c->data[i]);
            // }
        }

        s.watches[index(~c->data[0])].push(c);
        s.watches[index(~c->data[1])].push(c);
        out_clause = c;
        return true;
    }
}

bool Clause::locked(Solver& s) {
    return (const Clause *)s.reason[var(data[0])] == this;
}

void Clause::remove(Solver& s) {
    removeWatch(s.watches[index(~data[0])], this);
    removeWatch(s.watches[index(~data[1])], this);
    xfree(this);
}

bool Clause::simplify(Solver& s) {
    for (int i = 0; i < size(); i++) {
        if (s.value(data[i]) == l_True) 
            return true;
    }
    return false;
}

bool Clause::propagate(Solver& s, Lit p) {
    if (data[0] == ~p) {
        data[0] = data[1];
        data[1] = ~p;
    }

    if (s.value(data[0]) == l_True) {
        s.watches[index(p)].push(this);
        return true;
    }

    for (int i = 2; i < size(); i++) {
        if (s.value(data[i]) != l_False) {
            data[1] = data[i];
            data[i] = ~p;
            s.watches[index(~data[1])].push(this);
            return true;
        }
    }

    s.watches[index(p)].push(this);
    return s.enqueue(data[0], this);
}

void Clause::calcReason(Solver& s, Lit p, Vec<Lit>& out_reason) {
    out_reason.clear();
    for (int i = (p == lit_undef) ? 0 : 1; i < size(); i++) {
        out_reason.push(~data[i]);
    }
    if (learnt()) {
        s.clauseBumpActivity(this);
    }
}
