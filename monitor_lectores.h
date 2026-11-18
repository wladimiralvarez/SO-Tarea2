#pragma once

#include "monitor_rw.h"

// prioridad de lectores
class MonitorLectores : public MonitorRW {
public:
    explicit MonitorLectores(bool con_traza) : MonitorRW(Politica::Lectores, con_traza) {}

private:
    void admitir_lectura(std::unique_lock<std::mutex>& lk, long turno) override;
    void admitir_escritura(std::unique_lock<std::mutex>& lk, long turno) override;
    void liberar_lectura() override;
    void liberar_escritura() override;

    // TODO R3
};
