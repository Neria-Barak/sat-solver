#include "constraints.h"
#include "solver.h"
#include "types.h"
#include "sort.h"
#include <string>
#include <cstdio>
#include <cstdlib>

using namespace std;

char* readFile(FILE* in) {
    char* data = xmalloc<char>(65536);
    int cap = 65536;
    int size = 0;
    const int CHUNK = 65536;

    while (true) {
        int toread = CHUNK;
        if (size + toread > cap) {
            while (cap < size + toread) cap *= 2;
            data = xrealloc(data, cap);
        }
        size_t n = fread(&data[size], 1, toread, in);
        size += (int)n;
        if (n == 0) break;
    }
    data = xrealloc(data, size+1);
    data[size] = '\0';
    return data;
}

void skipWhitespace(char* text) {
    while ((*text >= 9 && *text <= 13) || *text == 32) text++;
}
void skipLine(char* text) {
    while (true) {
        if (*text == 0) return;
        if (*text == '\n') {
            text++;
            return;
    }
    text++;
}
}
int parseInt(char*& text) {
    int val = 0;
    bool neg = false;
    skipWhitespace(text);
    if (*text == '-') {
        neg = true;
        text++;
    } else if (*text == '+') {
        text++;
    }

    while (*text >= '0' && *text <= '9') {
        val = val * 10 + (*text - '0');
        text++;
    }
    return neg ? -val : val;
}

void readClause(char*& text, Solver& s, Vec<Lit>& lits) {
    int parsed_lit, var;
    lits.clear();
    while (true) {
        parsed_lit = parseInt(text);
        if (parsed_lit == 0) break;
        var = abs(parsed_lit) - 1;
        while (var >= s.numVars()) s.newVar();
        lits.push((parsed_lit > 0) ? Lit(var) : ~Lit(var));
    }
}

bool parse_dimacs_main(char* text, Solver& s) {
    Vec<Lit> lits;
    while (true) {
        skipWhitespace(text);
        if (*text == 0) break;
        else if (*text == 'c' || *text == 'p')
            skipLine(text);
        else {
            readClause(text, s, lits);
            if (!s.addClause(lits)) return false;
        }
    }
    return s.simplifyDB();
}

bool parse_dimacs(FILE* in, Solver& s) {
    char* text = readFile(in);
    bool ret = parse_dimacs_main(text, s);
    free(text);
    return ret;
}


int main(int argc, char** argv) {
    FILE* file = argc == 1 ? stdin : fopen(argv[1], "rb"); 

    if (file == NULL) {
        fprintf(stderr, "ERROR! Could not open file: %s\n", argc == 1 ? "<stdin>" : argv[1]),
        exit(1);
    }

    Solver s;
    bool st = parse_dimacs(file, s);

    if (!st) {
        printf("Trivial problem\nUNSATISFIABLE\n"),
        exit(20);
    }

    st = s.solve();
    printf(st ? "SAT\n" : "UNSAT\n");

    return 0;
}
