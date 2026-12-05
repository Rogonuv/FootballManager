#pragma once
#include "Equipo.h"
#include <random>

struct Partido {
    int local, visitante;
    int gl = -1, gv = -1;
};
double calcularLambda(const Equipo&, const Equipo&, bool);
void simularPartido(Partido&, Equipo&, Equipo&, std::mt19937&);
