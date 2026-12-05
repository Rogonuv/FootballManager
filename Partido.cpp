#include "Partido.h"
#include <algorithm>

using namespace std;

double calcularLambda(const Equipo&a, const Equipo&d, bool local) {
    return clamp((local ? 1.5:1.2) +(a.obtenerAtaque() - d.obtenerDefensa())*.08+(a.obtenerMediocampo() - d.obtenerMediocampo())*.03, .05, 8.0);
}

static void anotar(Equipo&e, int goles, mt19937&r) {
    vector<double>w;
    for (int i:e.titulares) {
        auto p = e.player[i].posicion;
        w.push_back((p == "DC" || p == "ATA" || p == "ED" || p == "EI") ? 6:(p == "MC" || p == "MED" || p == "MCO" || p == "MCD") ? 3:p == "POR" ? 0:1);
    }

    discrete_distribution<int>d(w.begin(), w.end());
    for (int g = 0; g<goles;++g) {
        int s = d(r);
        e.player[e.titulares[s]].ScoreGoal();
        if (bernoulli_distribution(.75)(r)) {
            auto aw = w;
            aw[s] = 0;
            discrete_distribution<int>a(aw.begin(), aw.end());
            e.player[e.titulares[a(r)]].Assist();
        }
    }

}

void simularPartido(Partido&p, Equipo&a, Equipo&b, mt19937&r) {
    if (p.gl >= 0)return;
    a.calcularPromedios();
    b.calcularPromedios();
    p.gl = poisson_distribution<int>(calcularLambda(a, b, true))(r);
    p.gv = poisson_distribution<int>(calcularLambda(b, a, false))(r);
    a.registrar(p.gl, p.gv);
    b.registrar(p.gv, p.gl);
    anotar(a, p.gl, r);
    anotar(b, p.gv, r);
}
