#include "Equipo.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace std;

Equipo::Equipo(string t):team(t) {
}

string Equipo::obtenerNombre() const {
    return team;
}

void Equipo::agregarJugador(Jugador j) {
    player.push_back(j);
}

void Equipo::mostrar() const {
    cout << team << '\n';
}

void Equipo::mostrarplantilla() const {
    for (size_t i = 0; i<player.size();++i) {
        cout << i + 1 << " " <<(find(titulares.begin(), titulares.end(), i) != titulares.end() ? "[XI] ":"[S] ");
        player[i].mostrar();
    }

}

void Equipo::elegirTitulares() {
    titulares.clear();
    vector<string> slots ={"POR", "LD", "DFC", "DFC", "LI", "MCD", "MC", "MCO", "ED", "DC", "EI"};
    for (auto p:slots) {
        int best = -1;
        for (size_t i = 0; i<player.size();++i) {
            auto q = player[i].posicion;
            bool match = q == p ||(q == "DEF" &&(p == "LD" || p == "DFC" || p == "LI")) ||(q == "MED" &&(p == "MCD" || p == "MC" || p == "MCO")) ||(q == "ATA" &&(p == "ED" || p == "DC" || p == "EI"));
            if (match && find(titulares.begin(), titulares.end(), i) == titulares.end() &&(best<0 || player[i].media>player[best].media))best = i;
        }
        if (best<0)throw runtime_error("Incomplete squad: "+team +" "+p);
        titulares.push_back(best);
    }

}

bool Equipo::cambiar(int a, int b) {
    if (a<0 || b<0 || a >= int(player.size()) || b >= int(player.size()))return false;
    auto it = find(titulares.begin(), titulares.end(), a);
    if (it == titulares.end() || find(titulares.begin(), titulares.end(), b) != titulares.end() || player[a].posicion != player[b].posicion)return false;
    *it = b;
    return true;
}

void Equipo::calcularPromedios() {
    double sums[3] ={};
    int n[3] ={};
    for (int i:titulares) {
        auto p = player[i].posicion;
        int k =(p == "ATA" || p == "DC" || p == "ED" || p == "EI") ? 0:(p == "MED" || p == "MC" || p == "MCD" || p == "MCO") ? 1:2;
        sums[k] += player[i].media;
        ++n[k];
    }

    avrgAttack = n[0] ? sums[0] / n[0]:0;
    avrgMidfield = n[1] ? sums[1] / n[1]:0;
    avrgDefense = n[2] ? sums[2] / n[2]:0;
}

void Equipo::mostrarPromedios() const {
    cout << "Attack: " << avrgAttack << " Midfield: " << avrgMidfield << " Defence: " << avrgDefense << '\n';
}

double Equipo::obtenerAtaque()const {
    return avrgAttack;
}

double Equipo::obtenerMediocampo()const {
    return avrgMidfield;
}

double Equipo::obtenerDefensa()const {
    return avrgDefense;
}

int Equipo::puntos()const {
    return 3*pg + pe;
}

void Equipo::registrar(int f, int c) {
    ++pj;
    gf += f;
    gc += c;
    if (f>c)++pg;
    else if (f == c)++pe;
    else++pp;
}
