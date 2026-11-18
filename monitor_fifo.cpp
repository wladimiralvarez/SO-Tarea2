#include "monitor_fifo.h"

// TODO R5

long MonitorFifo::asignar_turno() { return siguiente_turno++; }

void MonitorFifo::admitir_lectura(std::unique_lock<std::mutex>&, long) {}

void MonitorFifo::admitir_escritura(std::unique_lock<std::mutex>&, long) {}

void MonitorFifo::liberar_lectura() {}

void MonitorFifo::liberar_escritura() {}
