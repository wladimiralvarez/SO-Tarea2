#include "control_atomico_rw.h"
#include <thread>


void ControlAtomicoRW::entrar_lectura() {
    while (true){
        std::uint64_t w = estado.load();
        if (escritora_activa(w)){
            fallos_hebra.ocupado++;
            std::this_thread::yield();
            continue;
        }
        if (esperando(w)){
            fallos_hebra.escritoras_esperando++;
            std::this_thread::yield();
            continue;
        }
        if(estado.compare_exchange_weak(w, w + UNO_LECTORAS)){
            return;
        }
        fallos_hebra.cas++;
    }
}

void ControlAtomicoRW::salir_lectura() {
    estado.fetch_sub(UNO_LECTORAS);
    return;
    
}

void ControlAtomicoRW::entrar_escritura() {
    estado.fetch_add(UNO_ESPERANDO);
    while (true){
        std::uint64_t w = estado.load();
        if (lectoras(w) || escritora_activa(w)){
            fallos_hebra.ocupado++;
            std::this_thread::yield();
            continue;
        }
        if (estado.compare_exchange_weak(w, w - UNO_ESPERANDO + UNO_ESC_ACTIVA)){
            return;
        }
        fallos_hebra.cas++;
    }
}

void ControlAtomicoRW::salir_escritura() {
    estado.fetch_sub(UNO_ESC_ACTIVA);
    return;
}
