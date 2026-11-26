#pragma once
#include <deque>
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

    enum class TipoSolicitud {
        Lectura,
        Escritura
    };
    // Struct útil para representar a escritores y lectores con su turno respectivo dentro de la cola.
    struct Solicitud {
        long turno;
        TipoSolicitud tipo;
    };

    std::condition_variable cv;
    std::deque<Solicitud> cola;

    long siguiente_turno = 0;

    int lectores_activos = 0;
    bool escritor_activo = false;
};
