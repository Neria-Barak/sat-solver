#ifndef H_SOLVER
#define H_SOLVER


#include "constraints.h"
#include "types.h"

struct SearchParams {
    double  var_decay, clause_decay, random_var_freq;    // (reasonable values are: 0.95, 0.999, 0.02)    
    SearchParams(double v = 1, double c = 1, double r = 0) : var_decay(v), clause_decay(c), random_var_freq(r) { }
};

class Solver {
    Vec<Constraint*> constraints;
    Vec<Clause*> learnts;
    double clause_inc;
    double clause_decay;
    
    Vec<double> activity;
    double var_inc;
    double var_decay;
    VarOrder order;
    
    Vec<Vec<Constraint*>> watches;
    Vec<Vec<Constraint*>> undos;
    Queue<Lit> propQ;
    Vec<lbool> assignment;
    Vec<Lit> trail;
    Vec<int> trail_lim;
    Vec<Constraint*> reason;
    Vec<int> level;
    int root_level;
    

    void undoOne() {
        Lit p = trail.last();
        Var x = var(p);
        assignment[x] = l_Undef;
        reason[x] = NULL;
        level[x] = -1;
        order.undo(x);
        trail.pop();

        while (undos[x].size() > 0) {
            undos[x].last()->undo(*this, p);
            undos[x].pop();
        }
    }
    
public:
    Vec<lbool> model;

    friend class Clause;

    Solver() : clause_inc(1), clause_decay(1), var_inc(1), var_decay(1), order(assignment, activity) { }

    ~Solver(void) {
        for (int i = 0; i < learnts.size(); i++) learnts[i]->remove(*this);
        for (int i = 0; i < constraints.size(); i++) constraints[i]->remove(*this); 
    }

    inline int numVars() { return assignment.size(); }
    inline int numAssigned() { return trail.size(); }
    inline int numConstraints() { return constraints.size(); }
    inline int numLearnt() { return learnts.size(); }
    inline lbool value(Var x) { return assignment[x]; }
    inline lbool value(Lit x) { return sign(x) ? ~assignment[index(x)] : assignment[index(x)]; } 
    inline int decisionLevel() { return trail_lim.size(); }

    bool addClause(const Vec<Lit>& ps) {  
        Clause* c; 
        bool ok = Clause::clause_new(*this, ps, false, c); 
        if (c != NULL) constraints.push(c);
        return ok;
    }

    Var newVar() {
        int index = numVars();
        watches.push();
        watches.push();
        undos.push();
        reason.push(NULL);
        assignment.push(l_Undef);
        level.push(-1);
        activity.push(0.0);
        order.newVar();
        return index;
    }

    Constraint* propagate() {
        while (propQ.size() > 0) {
            Lit p = propQ.dequeue();
            Vec<Constraint*> tmp;
            watches[index(p)].moveTo(tmp);

            for (int i = 0; i < tmp.size(); i++) {
                if (!tmp[i]->propagate(*this, p)) {
                    for (int j = i+1; j < tmp.size(); j++) {
                        watches[index(p)].push(tmp[j]);
                    }
                    propQ.clear();
                    return tmp[i];
                }
            }
        }
        return NULL;
    }

    bool enqueue(Lit p, Constraint* from = NULL) {
        if (value(p) != l_Undef) {
            return value(p) == l_True;
        }
        assignment[var(p)] = lbool(!sign(p));
        level[var(p)] = decisionLevel();
        reason[var(p)] = from;
        trail.push(p);
        propQ.insert(p);
        return true;
    }

    void analyze(Constraint* conflict, Vec<Lit>& out_learnt, int& out_bt_level) {
        Vec<bool> seen(numVars(), false);
        int counter = 0;
        Lit p = lit_undef;
        Vec<Lit> p_reason;

        out_learnt.push(); // leave room for p
        out_bt_level = 0;

        do {
            p_reason.clear();
            conflict->calcReason(*this, p, p_reason);

            for (int i = 0; i < p_reason.size(); i++) {
                Lit q = p_reason[i];
                if (!seen[var(q)]) {
                    seen[var(q)] = true;
                    if (level[var(q)] == decisionLevel()) {
                        counter++;
                    } else if (level[var(q)] > 0) {
                        out_learnt.push(~q);
                        out_bt_level = __max(out_bt_level, level[var(q)]);
                    }
                }
            }

            do {
                p = trail.last();
                conflict = reason[var(p)];
                undoOne();
            } while (!seen[var(p)]);
            counter--;
        } while (counter > 0);
        out_learnt[0] = ~p;
    }

    void record(const Vec<Lit>& clause) {
        Clause* c;
        Clause::clause_new(*this, clause, true, c);
        enqueue(clause[0], c);
        if (c != NULL) learnts.push(c);
    }

    bool assume(Lit p) {
        trail_lim.push(trail.size());
        return enqueue(p);
    }

    void cancel() {
        int c = trail.size() - trail_lim.last();
        for (; c != 0; c--) {
            undoOne();
        }
        trail_lim.pop();
    }

    void cancelUntil(int level) {
        while (decisionLevel() > level) 
            cancel();
    }

    lbool search(int nof_conflicts, int nof_learnt, const SearchParams& params);

    bool solve(Vec<Lit>& assumptions);

    bool solve() { Vec<Lit> tmp; return solve(tmp); }

    void varBumpActivity(Lit l) {
        if (var_decay < 0) return;
        Var x = var(l);
        if ((activity[x] += var_inc) > 1e100) {
            varRescaleActivity();
        }
        order.update(x);
    }
    void varDecayActivity() {
        if (var_decay > 0)
            var_inc *= var_decay;
    }
    void varRescaleActivity() {
        for (int i = 0; i < numVars(); i++) {
            activity[i] *= 1e-100;
        }
        var_inc *= 1e-100;
    }
    void clauseBumpActivity(Clause* c) {
        if ((c->activity() += clause_inc) > 1e20) {
            clauseRescaleActivity();
        }
    }
    void clauseDecayActivity() {
        clause_inc *= clause_decay;
    }
    void clauseRescaleActivity() {
        for (int i = 0; i < numVars(); i++) {
            activity[i] *= 1e-20;
        }
        clause_inc *= 1e-20;
    }
    void decayActivities() {
        varDecayActivity();
        clauseDecayActivity();
    }
    bool simplifyDB();
    void reduceDB();

};

#endif