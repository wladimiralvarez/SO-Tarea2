#include "monitor_rw.h"

#include "monitor_escritores.h"
#include "monitor_fifo.h"
#include "monitor_lectores.h"

// turno de la solicitud en curso, para anotarlo tambien en Sale
static thread_local long turno_en_curso = -1;

MonitorRW::MonitorRW(Politica p, bool con_traza) : politica(p), con_traza(con_traza) {}

void MonitorRW::anotar(Tipo tipo, Accion accion, long turno) {
    if (con_traza) traza.push_back({id_hebra, tipo, accion, turno});
}

void MonitorRW::entrar_lectura() {
    std::unique_lock<std::mutex> lk(m);
    turno_en_curso = asignar_turno();
    anotar(Tipo::Lectora, Accion::Pide, turno_en_curso);
    admitir_lectura(lk, turno_en_curso);
    anotar(Tipo::Lectora, Accion::Entra, turno_en_curso);
}

void MonitorRW::salir_lectura() {
    std::unique_lock<std::mutex> lk(m);
    liberar_lectura();
    anotar(Tipo::Lectora, Accion::Sale, turno_en_curso);
}

void MonitorRW::entrar_escritura() {
    std::unique_lock<std::mutex> lk(m);
    turno_en_curso = asignar_turno();
    anotar(Tipo::Escritora, Accion::Pide, turno_en_curso);
    admitir_escritura(lk, turno_en_curso);
    anotar(Tipo::Escritora, Accion::Entra, turno_en_curso);
}

void MonitorRW::salir_escritura() {
    std::unique_lock<std::mutex> lk(m);
    liberar_escritura();
    anotar(Tipo::Escritora, Accion::Sale, turno_en_curso);
}

std::vector<AnotacionTraza> MonitorRW::obtener_traza() {
    std::unique_lock<std::mutex> lk(m);
    return traza;
}

std::unique_ptr<MonitorRW> crear_monitor(Politica p, bool con_traza) {
    switch (p) {
        case Politica::Lectores:   return std::make_unique<MonitorLectores>(con_traza);
        case Politica::Escritores: return std::make_unique<MonitorEscritores>(con_traza);
        case Politica::Fifo:       return std::make_unique<MonitorFifo>(con_traza);
    }
    return nullptr;
}
