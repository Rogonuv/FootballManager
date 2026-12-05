#include "Archivos.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>

using namespace std;

static vector<string> campos(string s) {
    if (!s.empty() && s.back() == '\r')s.pop_back();
    stringstream ss(s);
    vector<string>v;
    string x;
    while (getline(ss, x, ','))v.push_back(x);
    return v;
}

static ifstream abrir(string p) {
    ifstream f(p);
    if (!f)throw runtime_error("No se encuentra "+p);
    return f;
}

Liga cargarBase() {
    Liga l("Premier League");
    auto f = abrir("Equipos.txt");
    string s;
    while (getline(f, s)) {
        if (!s.empty() && s.back() == '\r')s.pop_back();
        if (!s.empty())l.agregarEquipo(Equipo(s));
    }

    auto g = abrir("Jugadores.txt");
    while (getline(g, s)) {
        if (s.empty())continue;
        auto v = campos(s);
        if (v.size() != 7)throw runtime_error("Fila invalida de Jugadores.txt");
        bool ok = false;
        for (auto&e:l.teams)if (e.obtenerNombre() == v[4]) {
            e.agregarJugador(Jugador(v[0], stoi(v[1]), stoi(v[2]), stoi(v[3]), v[4], stoi(v[5]), v[6]));
            ok = true;
            break;
        }
        if (!ok)throw runtime_error("Club desconocido: "+v[4]);
    }

    for (auto&e:l.teams)e.elegirTitulares();
    return l;
}

vector<Jugador> cargarDraft() {
    auto f = abrir("Draft.txt");
    vector<Jugador>v;
    string s;
    while (getline(f, s)) {
        if (s.empty())continue;
        auto c = campos(s);
        if (c.size()<6)throw runtime_error("Fila invalida de Draft.txt");
        v.emplace_back(c[0], stoi(c[1]), stoi(c[2]), stoi(c[3]), "", stoi(c[4]), c[5]);
    }

    return v;
}

void guardar(const Liga&l, const mt19937&r) {
    ofstream f("Partida.txt");
    if (!f)throw runtime_error("No se pudo guardar");
    f << "FM1 " << l.usuario << ' ' << l.jornada << ' ' << l.teams.size() << '\n' << r << '\n';
    for (auto&e:l.teams) {
        f << quoted(e.obtenerNombre()) << ' ' << e.pj << ' ' << e.pg << ' ' << e.pe << ' ' << e.pp << ' ' << e.gf << ' ' << e.gc << ' ' << e.player.size() << '\n';
        for (auto&j:e.player)f << quoted(j.name) << ' ' << j.age << ' ' << j.goals << ' ' << j.assists << ' ' << j.media << ' ' << quoted(j.posicion) << '\n';
        for (int i:e.titulares)f << i << ' ';
        f << '\n';
    }

    f << l.calendario.size() << '\n';
    for (auto&fecha:l.calendario) {
        f << fecha.size() << '\n';
        for (auto&p:fecha)f << p.local << ' ' << p.visitante << ' ' << p.gl << ' ' << p.gv << '\n';
    }

    if (!f)throw runtime_error("Error escribiendo partida");
}

Liga cargar(mt19937&r) {
    auto f = abrir("Partida.txt");
    Liga l("Premier League");
    string magic;
    size_t n;
    if (!(f>>magic>>l.usuario>>l.jornada>>n) || magic != "FM1" || n<2 || n>100 || l.usuario<0 || size_t(l.usuario) >= n)throw runtime_error("Partida invalida");
    f>>r;
    for (size_t i = 0; i<n;++i) {
        string t;
        size_t m;
        f>>quoted(t);
        Equipo e(t);
        if (!(f>>e.pj>>e.pg>>e.pe>>e.pp>>e.gf>>e.gc>>m) || m<11 || m>200)throw runtime_error("Plantilla invalida");
        for (size_t j = 0; j<m;++j) {
            string s, p;
            int a, g, as, med;
            if (!(f>>quoted(s)>>a>>g>>as>>med>>quoted(p)))throw runtime_error("Jugador invalido");
            e.agregarJugador(Jugador(s, a, g, as, t, med, p));
        }
        for (int j = 0; j<11;++j) {
            int k;
            if (!(f>>k) || k<0 || size_t(k) >= m)throw runtime_error("Alineacion invalida");
            e.titulares.push_back(k);
        }
        l.agregarEquipo(e);
    }

    size_t k;
    if (!(f>>k) || k>200 || l.jornada>k)throw runtime_error("Calendario invalido");
    for (size_t i = 0; i<k;++i) {
        size_t m;
        if (!(f>>m) || m>n / 2)throw runtime_error("Jornada invalida");
        vector<Partido> v;
        for (size_t j = 0; j<m;++j) {
            Partido p;
            if (!(f>>p.local>>p.visitante>>p.gl>>p.gv) || p.local<0 || p.visitante<0 || size_t(p.local) >= n || size_t(p.visitante) >= n)throw runtime_error("Partido invalido");
            v.push_back(p);
        }
        l.calendario.push_back(v);
    }

    return l;
}
