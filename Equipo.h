#pragma once
#include "Jugador.h"
#include <vector>

class Equipo {
    std::string team;
    double avrgAttack = 0, avrgMidfield = 0, avrgDefense = 0;
public:
    std::vector<Jugador> player;
    std::vector<int> titulares;
    int pj = 0, pg = 0, pe = 0, pp = 0, gf = 0, gc = 0;
    explicit Equipo(std::string t);
    std::string obtenerNombre() const;
    void agregarJugador(Jugador j);
    void mostrarplantilla() const;
    void mostrar() const;
    void elegirTitulares();
    bool cambiar(int titular, int suplente);
    void calcularPromedios();
    void mostrarPromedios() const;
    double obtenerAtaque() const;
    double obtenerMediocampo() const;
    double obtenerDefensa() const;
    int puntos() const;
    void registrar(int favor, int contra);
};
