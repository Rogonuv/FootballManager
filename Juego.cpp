#include "Juego.h"
#include "Archivos.h"
#include "Draft.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>

using namespace std;

static int leer() {
    string s;
    if (!getline(cin, s))return - 1;
    istringstream in(s);
    int n;
    char c;
    if (!(in>>n) || in>>c)return - 2;
    return n;
}

static string minusculas(string s) {
    for (char&c:s)c = tolower(static_cast<unsigned char>(c));
    return s;
}

void ejecutarJuego() {
    mt19937 r(random_device{}());
    cout << "FOOTBALL MANAGER\n1. Nueva partida\n2. Cargar partida\n";
    int modo = leer();
    if (modo != 1 && modo != 2)return;
    Liga l("Premier League");
    if (modo == 2)l = cargar(r);
    else {
        l = cargarBase();
        string nombre;
        while (true) {
            cout << "Nombre de tu club: ";
            if (!getline(cin, nombre))return;
            bool valido = nombre.find_first_not_of(" \t") != string::npos;
            for (auto&e:l.teams)if (minusculas(e.obtenerNombre()) == minusculas(nombre))valido = false;
            if (valido)break;
            cout << "Nombre invalido o repetido.\n";
        }
        l.usuario = l.teams.size();
        l.agregarEquipo(crearDraft(nombre, cargarDraft(), r));
        l.generarCalendario();
        l.teams[l.usuario].mostrarplantilla();
    }

    auto& e = l.teams[l.usuario];
    while (true) {
        cout << "\n" << e.obtenerNombre() << " | Jornadas " << l.jornada << "/" << l.calendario.size() << "\n1 Plantilla\n2 Clubes\n3 Plantilla rival\n4 Promedios\n5 Cambiar titular\n6 Proxima jornada\n7 Simular jornada\n8 Tabla\n9 Goleadores\n10 Asistencias\n11 Historial\n12 Guardar\n13 Simular resto de temporada\n0 Salir\n";
        int op = leer();
        if (op == 0 || op == -1)return;
        switch (op) {
            case 1:e.mostrarplantilla();
            break;
            case 2:l.mostrarequipos();
            break;
            case 3: {
                l.mostrarequipos();
                int i = leer() - 1;
                if (i >= 0 && i<int(l.teams.size()))l.teams[i].mostrarplantilla();
                break;
            }
            case 4: {
                l.mostrarequipos();
                int i = leer() - 1;
                if (i >= 0 && i<int(l.teams.size())) {
                    l.teams[i].calcularPromedios();
                    l.teams[i].mostrarPromedios();
                }
                break;
            }
            case 5: {
                e.mostrarplantilla();
                cout << "Numero del titular: ";
                int a = leer() - 1;
                cout << "Numero del suplente de igual posicion: ";
                int b = leer() - 1;
                cout <<(e.cambiar(a, b) ? "Cambio realizado\n":"Cambio invalido\n");
                break;
            }
            case 6:if (l.jornada<l.calendario.size())l.mostrarJornada(l.jornada);
            else cout << "Temporada finalizada\n";
            break;
            case 7:if (l.avanzar(r))l.mostrarJornada(l.jornada - 1);
            else cout << "Temporada finalizada\n";
            break;
            case 8:l.tabla();
            break;
            case 9:l.goleadores(false);
            break;
            case 10:l.goleadores(true);
            break;
            case 11:cout << "Numero de jornada jugada: ";
            {
                int j = leer();
                if (j>0 && size_t(j) <= l.jornada)l.mostrarJornada(j - 1);
                else cout << "Jornada invalida\n";
            }
            break;
            case 12:guardar(l, r);
            cout << "Partida guardada\n";
            break;
            case 13:while (l.avanzar(r)) {
            }
            l.tabla();
            break;
            default:cout << "Opcion invalida\n";
        }
        if ((op == 7 || op == 13) && l.jornada == l.calendario.size())cout << "Campeon: " << l.teams[l.clasificacion()[0]].obtenerNombre() << '\n';
    }

}
