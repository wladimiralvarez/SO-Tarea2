#include "monitor_lectores.h"

// TODO R3

void MonitorLectores::admitir_lectura(std::unique_lock<std::mutex>&, long) {}

void MonitorLectores::admitir_escritura(std::unique_lock<std::mutex>&, long) {}

void MonitorLectores::liberar_lectura() {}

void MonitorLectores::liberar_escritura() {}
