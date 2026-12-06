#include "Jugador.h"
#include <iostream>

Jugador::Jugador(std::string n, int a, int g, int as, std::string t, int m, std::string p):name(n), team(t), posicion(p), age(a), goals(g), assists(as), media(m) {
}

void Jugador::ScoreGoal() {
    ++goals;
}

void Jugador::Assist() {
    ++assists;
}

int Jugador::obtenerMedia() const {
    return media;
}

std::string Jugador::obtenerPosicion() const {
    return posicion;
}

void Jugador::mostrar() const {
    std::cout << name << " | " << positionLabel(posicion) << " | " << media << " | G: " << goals << " A: " << assists << '\n';
}
