#include "Juego.h"
#include <iostream>
#include <exception>

int main() {
    try {
        ejecutarJuego();
    } catch (const std::exception&e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
