#pragma once
#include <string>

// English position labels for display only. Saved data keeps the original codes.
inline std::string positionLabel(const std::string& p) {
    if (p == "POR") return "GK";
    if (p == "LD") return "RB";
    if (p == "LI") return "LB";
    if (p == "DFC") return "CB";
    if (p == "MCD") return "DM";
    if (p == "MC") return "CM";
    if (p == "MCO") return "AM";
    if (p == "ED") return "RW";
    if (p == "EI") return "LW";
    if (p == "DC") return "ST";
    if (p == "MED") return "MID";
    if (p == "ATA") return "FWD";
    return p;
}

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
