#include "monitor_fifo.h"

// TODO R5

long MonitorFifo::asignar_turno() { return siguiente_turno++; }

void MonitorFifo::admitir_lectura(std::unique_lock<std::mutex>& lk, long turno) {
    cola.push_back({turno,TipoSolicitud::Lectura}); // ingresamos a la cola al lector 
    // debe esperar hasta que no haya un escritor escribiendo y sea su turno en la cola
    cv.wait(lk, [&] {
        return !escritor_activo && cola.front().turno == turno;
    });
    lectores_activos++;
    cola.pop_front(); // sacamos de la cola el lector ya que ya fue atentido
    // notificamos a las lectores que están esperando, ya que pueden entrar si es que hay lectores activos.
    // ej. L1 -> L2 -> E1. L1 y L2 esperan, termina E1 y vuelven a intentar, L1 vuelve a esperar porque no es su turno
    // entra L2, pero mientras está activo L2 puede entrar L1, no es necesario esperar a que se libere.
    cv.notify_all(); 

}

void MonitorFifo::admitir_escritura(std::unique_lock<std::mutex>& lk, long turno) {
    cola.push_back({turno,TipoSolicitud::Escritura}); // ingresamos a la cola al escritor
    // debe esperar hasta que no haya un escritor escribiendo , sea su turno en la cola y los lectores anteriores no
    // estén activos
    cv.wait(lk, [&] {
        return !escritor_activo && cola.front().turno == turno && lectores_activos == 0;
    });
    escritor_activo= true;
    cola.pop_front(); // sacamos de la cola el escritor ya que ya fue atentido
}

void MonitorFifo::liberar_lectura() {
    lectores_activos--;
    // para no despertar innecesariamente a las escritoras, solo las llamamos cuando los lectores activos sean 0.
    // esto no es un problema para las lectoras que quieran entrar (que pueden si es que hay otras lectoras activas),
    // ya que son llamadas inmediatamente después que una lectora salga de la cola.
    if(lectores_activos == 0) cv.notify_all();
    

}

void MonitorFifo::liberar_escritura() {
    escritor_activo = false;
    // liberado una escritura, pueden entrar tanto escritores como lectores
    cv.notify_all();
}
