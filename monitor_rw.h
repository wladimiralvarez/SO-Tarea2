#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>
#include <vector>

#include "comun.h"

// monitor base, toma el mutex, anota la traza y delega la admisión a cada política
class MonitorRW : public ControlRW {
public:
    explicit MonitorRW(Politica p, bool con_traza = true);

    void entrar_lectura() override final;
    void salir_lectura() override final;
    void entrar_escritura() override final;
    void salir_escritura() override final;

    std::vector<AnotacionTraza> obtener_traza();
    Politica obtener_politica() const { return politica; }

private:
    // se llaman con el mutex tomado
    virtual void admitir_lectura(std::unique_lock<std::mutex>& lk, long turno) = 0;
    virtual void admitir_escritura(std::unique_lock<std::mutex>& lk, long turno) = 0;
    virtual void liberar_lectura() = 0;
    virtual void liberar_escritura() = 0;

    // Solo FIFO lo redefine
    virtual long asignar_turno() { return -1; }

    void anotar(Tipo tipo, Accion accion, long turno);

    Politica politica;
    bool con_traza;
    std::mutex m;
    std::vector<AnotacionTraza> traza;
};

std::unique_ptr<MonitorRW> crear_monitor(Politica p, bool con_traza);
