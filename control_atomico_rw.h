#pragma once

#include "comun.h"

// prioridad de escritores con atómicos y CAS
class ControlAtomicoRW : public ControlRW {
public:
    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

private:
    // TODO R9
};
