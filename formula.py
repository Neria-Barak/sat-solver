class Clause():
    def __init__(self, literals):
        self.literals = literals
        self.len = len(literals)

    # returns (is_satisfied, num_undef, last_undef_lit)
    def status(self, assignment):
        num_undef = 0
        last_undef = None
        for lit in self.literals:
            v = abs(lit)
            if v not in assignment:
                num_undef += 1
                last_undef = lit
            elif assignment[v] == (lit > 0):
                return True, -1, None
        return False, num_undef, last_undef
    
    def eval(self, assignment):
        any_undef = False
        for lit in self.literals:
            v = abs(lit)
            sign = lit > 0
            if v in assignment:
                if assignment[v] == sign:
                    return True
            else:
                any_undef = True
        return None if any_undef else False
    
    def remove_literal(self, index):
        del self.literals[index]
        self.len -= 1

    def subgroup(self, other):
        return set(self.literals).issubset(other.literals)
    
    def is_tautology(self):
        for lit in self.literals:
            if -lit in self.literals:
                return True
        return False
    
class CNF():
    def __init__(self, clauses):
        self.clauses = [Clause(c) for c in clauses]
        self.max_var = max(abs(l) for c in clauses for l in c)
        self.len = len(clauses)

    def eval(self, assignment):
        for clause in self.clauses:
            st = clause.eval(assignment)
            if st is False:
                return False
            if st is None:
                return None
        return True
    
    def add_clause(self, new):
        self.clauses.append(Clause(new))
        self.len += 1

    def remove_clause(self, index):
        del self.clauses[index]
        self.len -= 1

    def pure_literal_elimination(self):
        changed = True
        changed_once = False
        while changed:
            counts = {}
            changed = False
            for clause in self.clauses:
                for lit in clause.literals:
                    v = abs(lit)
                    counts.setdefault(v, 0)
                    counts[v] |= (1 if lit > 0 else 2)  # bitmask: 1=positive,2=negative
            for v, mask in counts.items():
                if mask != 0 and mask != 3:
                    changed = True
                    changed_once = True
                    for i, clause in enumerate(self.clauses):
                        if v in clause.literals or -v in clause.literals:
                            self.remove_clause(i)
        return changed_once
        
    def blocked_clause_elimination(self):

        def is_blocked(i, clause):
            for lit in clause.literals:
                literal_blocks = True
                for j, clause2 in enumerate(self.clauses):
                    if i == j:
                        continue
                    if -lit not in clause2.literals:
                        continue
                    
                    clause_disproves = True

                    for lit2 in clause2.literals:
                        if lit2 == -lit:
                            continue
                        if -lit2 in clause.literals:
                            clause_disproves = False
                            break
                            
                    if clause_disproves:
                        literal_blocks = False
                        break

                if literal_blocks:
                    return True
            return False

        changed = True
        while changed:
            len_before = self.len
            self.clauses = [c for i, c in enumerate(self.clauses) if not is_blocked(i, c)]
            self.len = len(self.clauses)

            changed = len_before != self.len
            # changed = False
            # for i, clause in enumerate(self.clauses):
            #     blocked = False
            #     for lit in clause.literals:
            #         literal_blocks = True
            #         for j, clause2 in enumerate(self.clauses):
            #             if i == j:
            #                 continue
            #             if -lit not in clause2.literals:
            #                 continue
                        
            #             clause_disproves = True

            #             for lit2 in clause2.literals:
            #                 if lit2 == -lit:
            #                     continue
            #                 if -lit2 in clause.literals:
            #                     clause_disproves = False
            #                     break
                                
            #             if clause_disproves:
            #                 literal_blocks = False
            #                 break

            #         if literal_blocks:
            #             blocked = True
            #             break

            #     if blocked:
            #         changed = True
            #         self.remove_clause(i)
            #         break                            
                    
    def subsumption(self):
        changed_once = False
        changed = True

        def self_subsumption(clause, lit, other):
            return all(x in other.literals or x == lit for x in clause.literals)
        
        while changed:
            changed = False
            to_delete = set()
            for i, clause in enumerate(self.clauses):
                for lit in clause.literals:
                    for j, clause2 in enumerate(self.clauses):
                        if i == j:
                            continue
                        if clause.subgroup(clause2):                        
                            changed = True
                            changed_once = True
                            to_delete.add(j)
                            continue

                        if -lit not in clause2.literals:
                            continue

                        if self_subsumption(clause, lit, clause2):
                            changed = True
                            changed_once = True
                            clause2.literals.remove(-lit)

            to_delete = list(to_delete)
            to_delete.sort(reverse=True)
            for i in to_delete:
                self.remove_clause(i)

        return changed_once
    
    def remove_tautologies(self):
        to_delete = []
        for i, clause in enumerate(self.clauses):
            if clause.is_tautology():
                to_delete.append(i)

        for i in to_delete[::-1]:
            self.remove_clause(i)

        for clause in self.clauses:
            for lit in clause.literals:
                while clause.literals.count(lit) > 1:
                    clause.literals.remove(lit)




if __name__ == "__main__":
    import random

    num_vars = 50

    changed = False
    while not changed:
        cnf = CNF([[random.randint(-num_vars, num_vars) for _ in range(4)] for _ in range(int(num_vars * 4.3))])
        for c in cnf.clauses:
            print(c.literals, end=',')
        print()
        cnf.remove_tautologies()
        changed = cnf.subsumption()
        print()