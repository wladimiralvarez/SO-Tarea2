#include "monitor_escritores.h"

// TODO R4

void MonitorEscritores::admitir_lectura(std::unique_lock<std::mutex>&, long) {}

void MonitorEscritores::admitir_escritura(std::unique_lock<std::mutex>&, long) {}

void MonitorEscritores::liberar_lectura() {}

void MonitorEscritores::liberar_escritura() {}
