#pragma once
#include "Partido.h"

class Liga {
    std::string name;
public:
    std::vector<Equipo> teams;
    std::vector<std::vector<Partido>> calendario;
    size_t jornada = 0;
    int usuario = -1;
    explicit Liga(std::string n);
    std::vector<Equipo>& trabajarteams();
    void agregarEquipo(Equipo e);
    void mostrarequipos() const;
    void generarCalendario();
    bool avanzar(std::mt19937&);
    void mostrarJornada(size_t) const;
    std::vector<int> clasificacion() const;
    void tabla() const;
    void goleadores(bool asistencias) const;
};
