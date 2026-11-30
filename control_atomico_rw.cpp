#include "control_atomico_rw.h"


void ControlAtomicoRW::entrar_lectura() {
    // TODO R9-R10: Esperar activamente mientras haya escritora activa o esperando,
    // admitir con CAS y registrar fallos en fallos_hebra.
}

void ControlAtomicoRW::salir_lectura() {
    // TODO R9: Decrementar lectoras activas de forma atómica.
}

void ControlAtomicoRW::entrar_escritura() {
    // TODO R9-R10: Registrar escritora esperando, esperar acceso exclusivo,
    // admitir con CAS (descontando espera y marcando activa) y registrar fallos.
}

void ControlAtomicoRW::salir_escritura() {
    // TODO R9: Liberar estado de escritora activa de forma atómica.
}