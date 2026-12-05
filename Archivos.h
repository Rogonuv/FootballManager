#pragma once
#include "Liga.h"

Liga cargarBase();
std::vector<Jugador> cargarDraft();
void guardar(const Liga&, const std::mt19937&);
Liga cargar(std::mt19937&);
