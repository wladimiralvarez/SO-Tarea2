#pragma once

#include "monitor_rw.h"

// política justa con turnos
class MonitorFifo : public MonitorRW {
public:
    explicit MonitorFifo(bool con_traza) : MonitorRW(Politica::Fifo, con_traza) {}

private:
    void admitir_lectura(std::unique_lock<std::mutex>& lk, long turno) override;
    void admitir_escritura(std::unique_lock<std::mutex>& lk, long turno) override;
    void liberar_lectura() override;
    void liberar_escritura() override;
    long asignar_turno() override;

    // TODO R5
    long siguiente_turno = 0;
};
