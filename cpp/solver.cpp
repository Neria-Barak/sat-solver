#include "solver.h"

lbool Solver::search(int nof_conflicts, int nof_learnt, const SearchParams& params) {
    int conflictC = 0;
    var_decay = 1 / params.var_decay;
    clause_decay = 1 / params.clause_decay;
    model.clear();

    while (true) {
        Constraint* conflict = propagate();
        if (conflict != NULL) {
            conflictC++;
            Vec<Lit> learnt_clause;
            int backtrack_level;
            if (decisionLevel() == root_level) return l_False;
            analyze(conflict, learnt_clause, backtrack_level);
            cancelUntil(__max(backtrack_level, root_level));
            record(learnt_clause);
            decayActivities();
        } else {
            if (decisionLevel() == 0) {
                simplifyDB();
            }

            if (learnts.size() - numAssigned() >= nof_learnt) {
                reduceDB();
            }

            if (numAssigned() == numVars()) {
                model.growTo(numVars());
                for (int i = 0; i < model.size(); i++) {
                    model[i] = (value(i) == l_True);
                }
                cancelUntil(root_level);
                return l_True;
            }

            if (conflictC > nof_conflicts) {
                cancelUntil(root_level);
                return l_Undef;
            }

            Lit p = Lit(order.select());
            assume(p);
        }
    }
}

bool Solver::simplifyDB() {
    if (propagate() != NULL) return false;

    for (int type = 0; type < 2; type++) {
        Vec<Constraint*> cs = (bool)type ? (Vec<Constraint*>&)learnts : constraints;

        int j = 0;
        for (int i = 0; i < cs.size(); i++) {
            if (cs[i]->simplify(*this)) {
                cs[i]->remove(*this);
            } else {
                cs[j++] = cs[i];
            }
        }
        cs.shrink(cs.size() - j);
    }
    return true;
}

struct activity_lt {
    bool operator () (Clause* x, Clause* y) {
        return x->activity() < y->activity();
    }
};
void Solver::reduceDB() {
    int i, j;
    double lim = clause_inc / learnts.size();

    sort(learnts, activity_lt());
    for (i=j=0; i < learnts.size()/2; i++) {
        if (!learnts[i]->locked(*this))
            learnts[i]->remove(*this);
        else 
            learnts[j++] = learnts[i];
    }
    for (; i < learnts.size(); i++) {
        if (!learnts[i]->locked(*this) && learnts[i]->activity() < lim)
            learnts[i]->remove(*this);
        else
            learnts[j++] = learnts[i];
    }
    learnts.shrink(i-j);
}

bool Solver::solve(Vec<Lit>& assumptions) {
    SearchParams params(0.95, 0.999, 0.02);
    double nof_conflicts = 100;
    double nof_learnts = numConstraints() / 3;
    lbool status = l_Undef;

    for (int i = 0; i < assumptions.size(); i++) {
        if (!assume(assumptions[i]) || propagate() != NULL) {
            cancelUntil(0);
            return false;
        }
    }
    root_level = decisionLevel();

    while (status == l_Undef) {
        status = search(nof_conflicts, nof_learnts, params);
        nof_conflicts *= 1.5;
        nof_learnts *= 1.1;
    }
    cancelUntil(0);
    return status == l_True;
}