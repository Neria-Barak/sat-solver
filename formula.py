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
    
    # def __iter__(self):
    #     self.i = 0
    #     return self
    
    # def __next__(self):
    #     if self.i < self.len:
    #         self.i += 1
    #         return self.literals[self.i - 1]
    #     raise StopIteration
    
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

    # def __iter__(self):
    #     self.i = 0
    #     return self
    
    # def __next__(self):
    #     if self.i < self.len:
    #         self.i += 1
    #         # print(type(self.clauses[self.i - 1]))
    #         return self.clauses[self.i - 1]
    #     raise StopIteration