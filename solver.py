from formula import *

class Solver():
    def __init__(self, cnf):
        self.cnf = CNF(cnf)
        self.assignment = {}
        self.trail = []
        self.antecedent = {}
        self.decision_level = 0
        self.decided_at = {}
        self.nodes = 0

    def preprocess(self):
        self.cnf.remove_tautologies()
        self.cnf.blocked_clause_elimination()
        self.cnf.subsumption()
        pass

    def unit_propagate_and_conflict(self):
        changed = True
        while changed:
            changed = False
            for clause in self.cnf.clauses:
                st, num_undef, last_undef = clause.status(self.assignment)
                if st is True:
                    continue
                if num_undef == 0:
                    # found a conflict
                    return clause
                if not last_undef:
                    return None
                # if clause is unsatisfied with one unasigned
                if num_undef == 1:
                    v = abs(last_undef)
                    sign = last_undef > 0
                    self.assignment[v] = sign
                    self.antecedent[v] = clause
                    self.trail.append(last_undef)
                    self.decided_at[v] = self.decision_level
                    changed = True
        return None
    
    def analyze(self, conflict):
        learned = set(conflict.literals)
        
        def count_level(clause):
            count = 0
            for lit in clause:
                if self.decided_at[abs(lit)] == self.decision_level:
                    count += 1
            return count
        
        while count_level(learned) > 1:
            next_lit = next(l for l in reversed(self.trail) if -l in learned)

            ant = self.antecedent[abs(next_lit)]

            learned = learned.union(set(ant.literals)) - {next_lit, -next_lit}

        self.cnf.add_clause(list(learned))

    def backjump(self, level):
        var = abs(self.trail[-1])
        while self.decided_at[var] > level:
            del self.assignment[var]
            self.trail.pop()
            if not self.trail:
                break
            var = abs(self.trail[-1])

    def solve(self):
        self.preprocess()

        while True:
            conflict = self.unit_propagate_and_conflict()
            if conflict:
                if self.decision_level == 0:
                    return False, self.nodes
                
                self.analyze(conflict)

                self.decision_level -= 1
                self.backjump(self.decision_level)

                continue

            if self.cnf.eval(self.assignment):
                return self.assignment.copy(), self.nodes
            
            self.decision_level += 1

            self.nodes += 1
            
            next_var = next(v+1 for v in range(self.cnf.max_var) if v+1 not in self.assignment)
            self.assignment[next_var] = True
            self.decided_at[next_var] = self.decision_level
            self.antecedent[next_var] = None
            self.trail.append(next_var)

if __name__ == '__main__':
    cnfs = [
        # 1. Easy: unit (SAT)
        [[1]],

        # 2. Easy: immediate contradiction (UNSAT)
        [[1], [-1]],

        # 3. Easy: small satisfiable
        [[1, 2], [-1, 3], [-2, -3]],

        # 4. Easy: small unsatisfiable
        [[1, 2], [1, -2], [-1, 2], [-1, -2]],

        # 5. Original example / mixed clause sizes
        [[1, 2, -3], [-1, 4], [-1, -2, -3, 4, 5]],

        # 6. Medium: planted-like example (SAT)
        [[1, 2, 3],
        [-2, -3, 4],
        [5, -6, -1],
        [-4, 3, 6],
        [1, -4, -5],
        [3, 2, -6],
        [-1, -2, 5],
        [-3, 4, 5],
        [2, -3, -6],
        [4, -5, 1],
        [-1, -4, -6],
        [2, 3, -5]],

        # 7. Medium: pigeonhole satisfiable (2 pigeons, 2 holes)
        [[1, 2], [3, 4], [-1, -3], [-2, -4]],

        # 8. Hard-ish: pigeonhole unsat (3 pigeons, 2 holes)
        [[1, 2], [3, 4], [5, 6],
        [-1, -3], [-1, -5], [-3, -5],
        [-2, -4], [-2, -6], [-4, -6]],

        # 9. Hard-ish: small Tseitin on 5-cycle (UNSAT for odd parity)
        [[5, 1], [-5, -1],   # node 0 (charge=1)
        [1, -2], [-1, 2],   # node 1 (charge=0)
        [2, -3], [-2, 3],   # node 2
        [3, -4], [-3, 4],   # node 3
        [4, -5], [-4, 5]],  # node 4

        # 10. Medium: random-looking small 3-SAT
        [[1, -2, 3], [-1, 4, -5], [2, -3, 5], [-4, -2, 6], [-6, 1, -3]],

        # 11. Medium: small UNSAT by forcing contradictory unit
        [[1, 2, 3],
        [1, 2, -3],
        [1, -2, 3],
        [1, -2, -3],
        [-1]],

        # 12. Medium/harder mixed clauses (random-ish)
        [[1, 2, 3],
        [-1, -2, 4],
        [2, -4, 5],
        [-3, 6, -7],
        [7, 8, -1],
        [-2, -5, 8],
        [3, -6, 1],
        [-8, 4, -7],
        [5, -1, 2],
        [-3, -4, -5]]
    ]

    for cnf in cnfs:
        print("CNF:", cnf)
        solver = Solver(cnf)
        sat = solver.solve()
        print(sat)
        # if sat: 
        #     print(assignment)
        print()
        assignment = {}