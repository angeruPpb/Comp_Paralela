#include <iostream>
#include <vector>
#include <string>
using namespace std;

struct Variable {
    string nombre;
    int valor;
    bool cargada;

    Variable(string n, int v = 0, bool c = false) : nombre(n), valor(v), cargada(c) {}
};

struct Instruction {
    string op;       
    string dest;     
    string src1;     
    string src2;     
    string estado;   

    Instruction(string o, string d, string s1, string s2)
        : op(o), dest(d), src1(s1), src2(s2), estado("WAITING") {}
};

Variable* getVar(vector<Variable>& vars, string name) {
    for (auto& v : vars)
        if (v.nombre == name)
            return &v;
    return nullptr;
}

int main() {
    vector<Variable> vars = {
        {"a", 2, true}, {"b", 3, true}, {"c"},
        {"d"}, {"e"}, {"f"}, {"g"}, {"h"}
    };

    vector<Instruction> program = {
        {"ADD", "h", "f", "a"},  // h = f + a
        {"ADD", "g", "f", "a"},    // g = f + a
        {"ADD", "c", "a", "b"},   // c = a + b
        {"ADD", "e", "c", "d"},    // e = c + d
        {"MUL", "f", "a", "a"},    // f = a * a
        {"MUL", "d", "h", "b"}   // d = h * b
    };

    int ciclo = 1;
    bool finished = false;

    while (!finished) {
        cout << "=== Ciclo " << ciclo++ << " ===\n";
        finished = true;

        for (auto& instr : program) {
            if (instr.estado == "FINISHED") continue;

            Variable* v1 = getVar(vars, instr.src1);
            Variable* v2 = getVar(vars, instr.src2);
            Variable* vd = getVar(vars, instr.dest);

            if (!v1->cargada || !v2->cargada) {
                instr.estado = "WAITING";
            } 
            else {
                if (instr.op == "ADD")
                    vd->valor = v1->valor + v2->valor;
                else if (instr.op == "MUL")
                    vd->valor = v1->valor * v2->valor;

                vd->cargada = true;
                instr.estado = "FINISHED";
            }

            cout << instr.dest << " = " << instr.op << "(" << instr.src1 << "," << instr.src2 
                 << ") --> " << instr.estado << "\n";

            if (instr.estado != "FINISHED") finished = false;
        }

        cout << "\n";
    }

    cout << "=== Resultados finales ===\n";
    for (auto& v : vars) {
        cout << v.nombre << " = " << v.valor << " (cargada=" << v.cargada << ")\n";
    }

    return 0;
}
