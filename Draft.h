#pragma once
#include "Equipo.h"
#include <random>

Equipo crearDraft(const std::string&, const std::vector<Jugador>&, std::mt19937&);
