#include "Liga.h"
#include <algorithm>
#include <numeric>
#include <iostream>
#include <iomanip>
#include <tuple>

using namespace std;

Liga::Liga(string n):name(n) {
}

vector<Equipo>& Liga::trabajarteams() {
    return teams;
}

void Liga::agregarEquipo(Equipo e) {
    teams.push_back(e);
}

void Liga::mostrarequipos()const {
    for (size_t i = 0; i<teams.size();++i)cout << i + 1 << ". " << teams[i].obtenerNombre() << '\n';
}

void Liga::generarCalendario() {
    calendario.clear();
    jornada = 0;
    vector<int> v(teams.size());
    iota(v.begin(), v.end(), 0);
    if (v.size() % 2)v.push_back(-1);
    if (v.size()<2)return;
    for (size_t r = 0; r<v.size() - 1;++r) {
        vector<Partido> fecha;
        for (size_t i = 0; i<v.size() / 2;++i) {
            int a = v[i], b = v[v.size() - 1 - i];
            if (a<0 || b<0)continue;
            if ((r + i) % 2)swap(a, b);
            fecha.push_back({a, b});
        }
        calendario.push_back(fecha);
        rotate(v.begin() + 1, v.end() - 1, v.end());
    }

    size_t n = calendario.size();
    for (size_t i = 0; i<n;++i) {
        auto f = calendario[i];
        for (auto&p:f)swap(p.local, p.visitante);
        calendario.push_back(f);
    }

}

bool Liga::avanzar(mt19937&r) {
    if (jornada >= calendario.size())return false;
    for (auto&p:calendario[jornada])simularPartido(p, teams[p.local], teams[p.visitante], r);
    ++jornada;
    return true;
}

void Liga::mostrarJornada(size_t j)const {
    if (j >= calendario.size())return;
    cout << "Jornada " << j + 1 << '\n';
    for (auto p:calendario[j]) {
        cout << teams[p.local].obtenerNombre() << " ";
        if (p.gl<0)cout << "vs";
        else cout << p.gl << " - " << p.gv;
        cout << " " << teams[p.visitante].obtenerNombre() << '\n';
    }

}

vector<int> Liga::clasificacion()const {
    vector<int> v(teams.size());
    iota(v.begin(), v.end(), 0);
    sort(v.begin(), v.end(), [&](int a, int b) {
        auto&x = teams[a];
        auto&y = teams[b];
        auto k = make_tuple(x.puntos(), x.gf - x.gc, x.gf);
        auto l = make_tuple(y.puntos(), y.gf - y.gc, y.gf);
        return k != l ? k>l:x.obtenerNombre()<y.obtenerNombre();
    });
    return v;
}

void Liga::tabla()const {
    cout << left << setw(30) << "Club" << " PJ PG PE PP GF GC DG PTS\n";
    for (int i:clasificacion()) {
        auto&e = teams[i];
        cout << left << setw(30) << e.obtenerNombre() << right << setw(3) << e.pj << setw(3) << e.pg << setw(3) << e.pe << setw(3) << e.pp << setw(3) << e.gf << setw(3) << e.gc << setw(3) << e.gf - e.gc << setw(4) << e.puntos() << '\n';
    }

}

void Liga::goleadores(bool a)const {
    vector<const Jugador*>v;
    for (auto&e:teams)for (auto&j:e.player)v.push_back(&j);
    sort(v.begin(), v.end(), [&](auto x, auto y) {
        int s = a ? x->assists:x->goals, t = a ? y->assists:y->goals;
        return s != t ? s>t:x->name<y->name;
    });
    for (size_t i = 0; i<min(size_t(15), v.size());++i) {
        auto j = v[i];
        cout << j->name << " (" << j->team << ") " <<(a ? j->assists:j->goals) << '\n';
    }

}
