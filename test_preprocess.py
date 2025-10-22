import formula
from solver import *
import os

def parse_dimacs(path: str):
    clauses = []
    current = []
    with open(path, "r") as f:
        for raw in f:
            line = raw.strip()
            if not line or line.startswith('c'):
                continue
            if line.startswith('p'):
                continue
            parts = line.split()
            for token in parts:
                try:
                    lit = int(token)
                except ValueError:
                    continue
                if lit == 0:
                    if current:
                        clauses.append(current)
                        current = []
                else:
                    current.append(lit)
    if current:
        clauses.append(current)
    return clauses

def test_formula(cnf):
    len_before = cnf.len
    cnf.remove_tautologies()
    cnf.blocked_clause_elimination()
    cnf.subsumption()
    len_after = cnf.len
    return len_before, len_after

def test_file(path):
    cnf = formula.CNF(parse_dimacs(path))

    len_before, len_after = test_formula(cnf)
    diff = len_before - len_after

    print(f'Results for {path}:')
    print(f'Before={len_before}, After={len_after}, Diff={diff}')
    return diff

def main():
    formulas_path = "C:/Users/neria/Projects/sat-solver/benchmarks/formulas/"
    formulas_dir = os.fsdecode(formulas_path)

    sum_diff = 0
    count = 0
    for file in os.listdir(formulas_dir):
        # filename = os.fsdecode(file)

        sum_diff += test_file(formulas_path + file)
        count += 1

    print()
    print(f'Average difference: {sum_diff / count}')

if __name__ == "__main__":
    main()
    