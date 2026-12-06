#include "Draft.h"
#include <algorithm>
#include <stdexcept>

using namespace std;

Equipo crearDraft(const string&nombre, const vector<Jugador>&pool, mt19937&r) {
    Equipo e(nombre);
    for (string p:{"POR", "LD", "LI", "DFC", "MCD", "MC", "MCO", "ED", "DC", "EI"}) {
        vector<Jugador> v;
        for (auto j:pool)if (j.posicion == p)v.push_back(j);
        int n = p == "DFC" ? 4:2;
        if (int(v.size())<n)throw runtime_error("Incomplete draft pool: "+p);
        shuffle(v.begin(), v.end(), r);
        for (int i = 0; i<n;++i) {
            v[i].team = nombre;
            v[i].goals = v[i].assists = 0;
            e.agregarJugador(v[i]);
        }
    }

    e.elegirTitulares();
    return e;
}
