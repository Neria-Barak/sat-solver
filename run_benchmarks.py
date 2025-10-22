import formula
from solver import *
import os
import time
import pysat.formula as pyf
import pysat.solvers as pys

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


def run_file(path):
    print(f'Running {path}')
    clauses = parse_dimacs(path)
    my_solver = Solver(clauses)

    start = time.perf_counter()
    res, nodes = my_solver.solve()
    res = res is not False
    elapsed = time.perf_counter() - start

    with pys.Solver(bootstrap_with=pyf.CNF(from_clauses=clauses)) as solver:
        sat = solver.solve()

    if sat != res:
        print(f'Mismatch! got {res} expected {sat}')
    else:
        print(f'Result: {res}, Nodes: {nodes}, Time: {elapsed}')

    return nodes

def run_benchmarks(path):
    formulas_dir = os.fsdecode(path)

    sum_nodes = 0
    count = 0

    for file in os.listdir(formulas_dir):
        sum_nodes += run_file(path + file)
        count += 1

    print()
    print(f'Average number of nodes generated: {sum_nodes / count}')

def main():
    formulas_path = "C:/Users/neria/Projects/sat-solver/benchmarks/formulas/"
    run_benchmarks(formulas_path)

if __name__ == "__main__":
    main()
