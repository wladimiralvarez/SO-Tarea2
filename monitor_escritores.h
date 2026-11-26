#pragma once

#include "monitor_rw.h"

// prioridad de escritores
class MonitorEscritores : public MonitorRW {
public:
    explicit MonitorEscritores(bool con_traza) : MonitorRW(Politica::Escritores, con_traza) {}

private:
    void admitir_lectura(std::unique_lock<std::mutex>& lk, long turno) override;
    void admitir_escritura(std::unique_lock<std::mutex>& lk, long turno) override;
    void liberar_lectura() override;
    void liberar_escritura() override;

    // TODO R4
    // variables de sincronizacion
    std::condition_variable cv_lectores;
    std::condition_variable cv_escritores;

    // estados para admitir lectores y escritores
    int lectores_activos = 0;
    int escritores_esperando = 0;
    bool escritor_activo = false;

};
