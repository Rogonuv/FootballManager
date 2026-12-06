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
    cout << "FOOTBALL MANAGER\n1. New game\n2. Load game\n";
    int modo = leer();
    if (modo != 1 && modo != 2)return;
    Liga l("Premier League");
    bool dirty = modo == 1;
    if (modo == 2)l = cargar(r);
    else {
        l = cargarBase();
        string nombre;
        while (true) {
            cout << "Your club name: ";
            if (!getline(cin, nombre))return;
            bool valido = nombre.find_first_not_of(" \t") != string::npos;
            for (auto&e:l.teams)if (minusculas(e.obtenerNombre()) == minusculas(nombre))valido = false;
            if (valido)break;
            cout << "Invalid or duplicate club name.\n";
        }
        l.usuario = l.teams.size();
        l.agregarEquipo(crearDraft(nombre, cargarDraft(), r));
        l.generarCalendario();
        l.teams[l.usuario].mostrarplantilla();
    }

    auto& e = l.teams[l.usuario];
    while (true) {
        cout << "\n" << e.obtenerNombre() << " | Matchdays " << l.jornada << "/" << l.calendario.size() << "\n1 Squad\n2 Clubs\n3 Rival squad\n4 Team ratings\n5 Change starter\n6 Next matchday\n7 Simulate matchday\n8 Standings\n9 Top scorers\n10 Assists\n11 Match history\n12 Save game\n13 Simulate remaining season\n0 Exit\n";
        int op = leer();
        if (op == -1) return;
        if (op == 0) {
            if (!dirty) return;
            cout << "Unsaved changes. 1 Save and exit, 2 Exit without saving, 3 Cancel\n";
            int choice = leer();
            if (choice == 1) { guardar(l, r); return; }
            if (choice == 2 || choice == -1) return;
            continue;
        }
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
                cout << "Starter number: ";
                int a = leer() - 1;
                cout << "Substitute number (same position): ";
                int b = leer() - 1;
                bool changed = e.cambiar(a, b);
                if (changed) dirty = true;
                cout << (changed ? "Lineup updated\n" : "Invalid lineup change\n");
                break;
            }
            case 6:if (l.jornada<l.calendario.size())l.mostrarJornada(l.jornada);
            else cout << "Season complete\n";
            break;
            case 7:if (l.avanzar(r)) { dirty = true; l.mostrarJornada(l.jornada - 1); }
            else cout << "Season complete\n";
            break;
            case 8:l.tabla();
            break;
            case 9:l.goleadores(false);
            break;
            case 10:l.goleadores(true);
            break;
            case 11:cout << "Completed matchday number: ";
            {
                int j = leer();
                if (j>0 && size_t(j) <= l.jornada)l.mostrarJornada(j - 1);
                else cout << "Invalid matchday\n";
            }
            break;
            case 12:guardar(l, r);
            dirty = false;
            cout << "Game saved\n";
            break;
            case 13:while (l.avanzar(r)) {
                dirty = true;
            }
            l.tabla();
            break;
            default:cout << "Invalid option\n";
        }
        if ((op == 7 || op == 13) && l.jornada == l.calendario.size())cout << "Champion: " << l.teams[l.clasificacion()[0]].obtenerNombre() << '\n';
    }

}
