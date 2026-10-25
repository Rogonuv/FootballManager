#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <cctype>
#include <limits>
#include <ctime>
#include <cstdlib>
#include <cmath>

using namespace std;



class Jugador {

private:
    string name;
    int goals;
    int assists;
    int age;
    string team;
    int media;
    string posicion;

public:

    Jugador(string n, int a, int g, int as, string t, int m, string p) {
        name = n;
        age = a;
        goals = g;
        assists = as;
        team = t;
        media = m;
        posicion = p;
    }

    void ScoreGoal() {
        goals++;
    }

       int obtenerMedia() {
    return media;
}
    
    string obtenerPosicion() {
    return posicion;
}


    void mostrar() {
    cout << name << " || "
         << posicion << " || "
         << media << endl;

    cout << "Goles: " << goals
         << " || Asistencias: " << assists << endl;

    cout << endl;
    }

};

class Equipo {

    private:
    string team;
    vector<Jugador> player;

    double avrgAttack;
    double avrgMidfield;
    double avrgDefense;


    public:

    Equipo(string t) {
        team = t;
}

    void mostrarplantilla() {
      for (int i = 0; i < player.size(); i++) {
        player[i].mostrar();
      }
}
    



    string obtenerNombre() {
        return team;
    }



    void agregarJugador(Jugador jugador) {
    player.push_back(jugador);
}



    void mostrar() {
    cout << "Team: " << team << endl;
}


 
    void calcularPromedios(){

 
    int sumAtaque = 0;
    int sumMedio = 0;
    int sumDefensa = 0;
    int cantidadAtacantes = 0;
    int cantidadMedio = 0;
    int cantidadDefensas = 0;
    
    
    for(int i = 0; i < player.size(); i++) {

        if (player[i].obtenerPosicion() == "DC") {
            sumAtaque += player[i].obtenerMedia();
            cantidadAtacantes++;
        }
        if (player[i].obtenerPosicion() == "EI") {
            sumAtaque += player[i].obtenerMedia();
            cantidadAtacantes++;
        }
        if (player[i].obtenerPosicion() == "ED") {
            sumAtaque += player[i].obtenerMedia();
            cantidadAtacantes++;
        }
    }

    avrgAttack = (double)sumAtaque / cantidadAtacantes;

    for(int i = 0; i < player.size(); i++) {

        if (player[i].obtenerPosicion() == "MCD") {
            sumMedio += player[i].obtenerMedia();
            cantidadMedio++;
        }
        if (player[i].obtenerPosicion() == "MC") {
            sumMedio += player[i].obtenerMedia();
            cantidadMedio++;
        }
        if (player[i].obtenerPosicion() == "MCO") {
            sumMedio += player[i].obtenerMedia();
            cantidadMedio++;
        }
    }

    avrgMidfield = (double)sumMedio / cantidadMedio;
    
    for(int i = 0; i < player.size(); i++) {

        if (player[i].obtenerPosicion() == "LI") {
            sumDefensa += player[i].obtenerMedia();
            cantidadDefensas++;
        }
        if (player[i].obtenerPosicion() == "LD") {
            sumDefensa += player[i].obtenerMedia();
            cantidadDefensas++;
        }
        if (player[i].obtenerPosicion() == "DFC") {
            sumDefensa += player[i].obtenerMedia();
            cantidadDefensas++;
        }
        if (player[i].obtenerPosicion() == "POR") {
            sumDefensa += player[i].obtenerMedia();
            cantidadDefensas++;
        }
    }

    avrgDefense = (double)sumDefensa / cantidadDefensas;


}



void mostrarPromedios() {

    cout << "Ataque: " << avrgAttack << endl;
    cout << "Mediocampo: " << avrgMidfield << endl;
    cout << "Defensa: " << avrgDefense << endl;

}



double obtenerAtaque() {
    return avrgAttack;
}

double obtenerMediocampo() {
    return avrgMidfield;
}

double obtenerDefensa() {
    return avrgDefense;
}



};
    



class Liga {

    private:
    string name;
    vector<Equipo> teams;
    
    public:
    
    Liga(string n) {
        name = n; 
}
    
    vector<Equipo>& trabajarteams() {
        return teams;
    }

    void mostrarequipos() {
    for (int i = 0; i < teams.size(); i++) {
        teams[i].mostrar();
    }
}

    void agregarEquipo(Equipo equipo) {
    teams.push_back(equipo);
}
};
    

string minusculas(string texto) {

    for (int i = 0; i < texto.size(); i++) {
        texto[i] = tolower(texto[i]);
    }

    return texto;
}






void menu(Equipo& miequipo, Liga& premierLeague) {
    int opcion = 0;
    
    while (true) {

    cout << "1. Ver mi plantilla." << endl;
    cout << "2. Ver los demas clubes." << endl;
    cout << "3. Ver la plantilla de otro club" << endl;
    cout << "4. Ver el promedio por ataque, mediocampo y defensa de un equipo." << endl;
    cout << "5. Salir." << endl;
    

    
    string volver;
    
    cin >> opcion;

while (cin.fail()) {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "Entrada incorrecta. Escriba un numero: ";
    cin >> opcion;
}
   
    
    if (opcion == 1) {
        miequipo.mostrarplantilla();
        
        cout << "Para otra accion, escriba \"Volver\"." << endl;

        cin >> volver;
       while (minusculas(volver) != minusculas("Volver")) {
         
        cout << "Comando no reconocido, escriba volver para retornar a menu." << endl;
            cin >> volver;
       }
        
    }
    if (opcion == 2) {
        premierLeague.mostrarequipos();

        cout << "Para otra accion, escriba \"Volver\"." << endl;
        cin >> volver;
        while (minusculas(volver) != minusculas("Volver")) {
         
        cout << "Comando no reconocido, escriba volver para retornar a menu." << endl;
            cin >> volver;
       }
        

    }
    if (opcion == 3) {
        string choice;
        cout << "Que plantilla desea ver?" << endl;

        cin.ignore();
        getline(cin, choice);

int i = 0;

while (true) {

    if (i < premierLeague.trabajarteams().size()) {

        if (minusculas(choice) ==
    minusculas(premierLeague.trabajarteams()[i].obtenerNombre())) {

            cout << "Aqui esta la plantilla de " << choice << ": " << endl;
            premierLeague.trabajarteams()[i].mostrarplantilla();

            break;
        }
        else {
            i++;
        }
    }
    else {
        cout << "Equipo no encontrado." << endl;
        break;
    }
}

    }
    

    if (opcion == 4) {
    
    string choice;

    cout << "Que plantilla desea ver?" << endl;

    cin.ignore();
    getline(cin, choice);

int i = 0;

while (true) {

    if (i < premierLeague.trabajarteams().size()) {

        if (minusculas(choice) ==
    minusculas(premierLeague.trabajarteams()[i].obtenerNombre())) {

            cout << "Aqui esta el promedio de " << choice << ": " << endl;
            premierLeague.trabajarteams()[i].calcularPromedios();
            premierLeague.trabajarteams()[i].mostrarPromedios();
            cout << endl;

            break;
        }
        else {
            i++;
        }
    }
    else {
        cout << "Equipo no encontrado." << endl;
        break;
    }

    }
}

if (opcion == 5) {
    return;
    }


}

}






void sortearPosicion(int min, int max, int cantidad, vector<int>& sorteados) {

    int sorteoPrevio = rand() % (max - min + 1) + min;
    sorteados.push_back(sorteoPrevio);

    int sorteoNuevo = rand() % (max - min + 1) + min;

    while (sorteoNuevo == sorteoPrevio) {
        sorteoNuevo = rand() % (max - min + 1) + min;
    }

    sorteados.push_back(sorteoNuevo);

    if (cantidad > 2) {

        int sorteo1 = rand() % (max - min + 1) + min;

        while ((sorteo1 == sorteoPrevio) ||
               (sorteo1 == sorteoNuevo)) {

            sorteo1 = rand() % (max - min + 1) + min;
        }

        sorteados.push_back(sorteo1);

        int sorteo2 = rand() % (max - min + 1) + min;

        while ((sorteo2 == sorteoPrevio) ||
               (sorteo2 == sorteo1) ||
               (sorteo2 == sorteoNuevo)) {

            sorteo2 = rand() % (max - min + 1) + min;
        }

        sorteados.push_back(sorteo2);
    }
}







double calcularLambda(Equipo& atacante, Equipo& defensor, bool esLocal) {

    double golesBase;

    if (esLocal == true) {
        golesBase = 1.5;
    }
    else {
        golesBase = 1.2;
    }

    double diferenciaAtaque =
        atacante.obtenerAtaque() - defensor.obtenerDefensa();

    double diferenciaMedio =
        atacante.obtenerMediocampo() - defensor.obtenerMediocampo();

    double lambda =
        golesBase +
        (diferenciaAtaque * 0.08) +
        (diferenciaMedio * 0.03);

    return lambda;
}





double poisson(int goles, double lambda) {
    return (pow(lambda, goles) * exp(-lambda)) / tgamma(goles + 1);
}

int simularGoles(double lambda) {

    double numeroAleatorio = (double)rand() / RAND_MAX;

    double probabilidadAcumulada = 0;

    for (int goles = 0; goles <= 10; goles++) {

        probabilidadAcumulada += poisson(goles, lambda);

        if (numeroAleatorio <= probabilidadAcumulada) {
            return goles;
        }
    }

    return 10;
}





void simularPartido(Equipo& local, Equipo& visitante) {

    local.calcularPromedios();
    visitante.calcularPromedios();

    double lambdaLocal =
        calcularLambda(local, visitante, true);

    double lambdaVisitante =
        calcularLambda(visitante, local, false);

    int golesLocal = simularGoles(lambdaLocal);
    int golesVisitante = simularGoles(lambdaVisitante);

    cout << local.obtenerNombre() << " "
         << golesLocal << " - "
         << golesVisitante << " "
         << visitante.obtenerNombre() << endl;
}








int main() {

    srand(time(0));

    string linea;





Liga premierLeague("Premier League");



        ifstream archivoEquipos("Equipos.txt");

        while (getline(archivoEquipos, linea)) {
            premierLeague.agregarEquipo(Equipo(linea));
        }   


        archivoEquipos.close();








        ifstream archivoJugadores("Jugadores.txt");
     

       while (getline(archivoJugadores, linea)) {

    int coma1 = linea.find(",");
    int coma2 = linea.find(",", coma1 + 1);
    int coma3 = linea.find(",", coma2 + 1);
    int coma4 = linea.find(",", coma3 + 1);
    int coma5 = linea.find(",", coma4 + 1);
    int coma6 = linea.find(",", coma5 + 1);

    string nombre = linea.substr(0, coma1);
    int edad = stoi(linea.substr(coma1 + 1, coma2 - coma1 - 1));
    int goles = stoi(linea.substr(coma2 + 1, coma3 - coma2 - 1));
    int asistencias = stoi(linea.substr(coma3 + 1, coma4 - coma3 - 1));
    string equipo = linea.substr(coma4 + 1, coma5 - coma4 - 1);
    int media = stoi(linea.substr(coma5 + 1, coma6 - coma5 - 1));
    string posicion = linea.substr(coma6 + 1);

    for (int i = 0; i < premierLeague.trabajarteams().size(); i++) {

        if (minusculas(equipo) ==
            minusculas(premierLeague.trabajarteams()[i].obtenerNombre())) {

            premierLeague.trabajarteams()[i].agregarJugador(
                Jugador(nombre, edad, goles, asistencias, equipo, media, posicion)
            );
        }
    }
}
        archivoJugadores.close();
        
       





       string equipo;

cout << "Cree el nombre de su equipo que jugara en la premier league" << endl;
getline(cin, equipo);

int i = 0;

while (true) {

    if (i < premierLeague.trabajarteams().size()) {

        if (minusculas(equipo) ==
    minusculas(premierLeague.trabajarteams()[i].obtenerNombre())) {

            cout << "Ese equipo ya existe. Ingrese otro nombre: ";
            getline(cin, equipo);

            i = 0;
        }
        else {
            i++;
        }
    }
    else {
        break;
    }
}

Equipo miequipo(equipo);

cout << "Bienvenido a " << equipo << endl;






vector<int> sorteados;

sortearPosicion(0, 5, 2, sorteados);    // POR
sortearPosicion(6, 11, 2, sorteados);   // LD
sortearPosicion(12, 17, 2, sorteados);  // LI
sortearPosicion(18, 29, 4, sorteados);  // DFC
sortearPosicion(30, 35, 2, sorteados);  // MCD
sortearPosicion(36, 41, 2, sorteados);  // MC
sortearPosicion(42, 47, 2, sorteados);  // MCO
sortearPosicion(48, 53, 2, sorteados);  // ED
sortearPosicion(54, 59, 2, sorteados);  // DC
sortearPosicion(60, 65, 2, sorteados);  // EI


ifstream archivoDraft("Draft.txt");

i = 0;

while (getline(archivoDraft, linea)) {

    for (int j = 0; j < sorteados.size(); j++) {

        if (i == sorteados[j]) {

            int coma1 = linea.find(",");
            int coma2 = linea.find(",", coma1 + 1);
            int coma3 = linea.find(",", coma2 + 1);
            int coma4 = linea.find(",", coma3 + 1);
            int coma5 = linea.find(",", coma4 + 1);
            int coma6 = linea.find(",", coma5 + 1);

            string nombre = linea.substr(0, coma1);
            int edad = stoi(linea.substr(coma1 + 1, coma2 - coma1 - 1));
            int goles = stoi(linea.substr(coma2 + 1, coma3 - coma2 - 1));
            int asistencias = stoi(linea.substr(coma3 + 1, coma4 - coma3 - 1));
            int media = stoi(linea.substr(coma4 + 1, coma5 - coma4 - 1));
            string posicion = linea.substr(coma5 + 1, coma6 - coma5 - 1);

            miequipo.agregarJugador(
                Jugador(nombre, edad, goles, asistencias, equipo, media, posicion)
            );
        }
    }

    i++;
}
archivoDraft.close();

cout << endl;
cout << "Aqui esta su plantilla sorteada:" << endl << endl;

premierLeague.agregarEquipo(miequipo);
miequipo.mostrarplantilla();

cout << "Se usa un sistema 4-3-3 con un MCD, MC y MCO en el mediocampo" << endl;

miequipo.calcularPromedios();
miequipo.mostrarPromedios();


Equipo& local = premierLeague.trabajarteams()[0];
Equipo& visitante = premierLeague.trabajarteams()[1];

local.calcularPromedios();
visitante.calcularPromedios();

double lambdaLocal = calcularLambda(local, visitante, true);
double lambdaVisitante = calcularLambda(visitante, local, false);

cout << "Partido: " << local.obtenerNombre()
     << " vs " << visitante.obtenerNombre() << endl;

cout << "Lambda local: " << lambdaLocal << endl;
cout << "Lambda visitante: " << lambdaVisitante << endl;



int golesLocal = simularGoles(lambdaLocal);
int golesVisitante = simularGoles(lambdaVisitante);

cout << endl;
cout << local.obtenerNombre() << " "
     << golesLocal << " - "
     << golesVisitante << " "
     << visitante.obtenerNombre() << endl;



menu(miequipo, premierLeague);



        return 0;
}