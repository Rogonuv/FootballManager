#pragma once
#include <string>

class Jugador {
public:
    std::string name, team, posicion;
    int age, goals, assists, media;
    Jugador(std::string n, int a, int g, int as, std::string t, int m, std::string p);
    void ScoreGoal();
    void Assist();
    void mostrar() const;
    int obtenerMedia() const;
    std::string obtenerPosicion() const;
};
