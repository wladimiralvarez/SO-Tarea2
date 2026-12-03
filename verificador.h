#pragma once

#include <string>
#include <vector>

#include "comun.h"

struct ResultadoVerificacion {
    bool ok = true;
    long anotacion = -1;   // primera anotación que incumple una regla
    std::string regla;
    long evidencia = 0;    // veces que la regla de prioridad llegó a ponerse a prueba
};

ResultadoVerificacion verificar_traza(const std::vector<AnotacionTraza>& traza, Politica politica);
void ver_traza(const std::vector<AnotacionTraza>& traza);