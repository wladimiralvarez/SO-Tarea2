#include "monitor_escritores.h"

// TODO R4

void MonitorEscritores::admitir_lectura(std::unique_lock<std::mutex>& lk, long) {
    
    cv_lectores.wait(lk, [&] {
        return !escritor_activo &&
               escritores_esperando == 0;
    });
    lectores_activos++;
}
void MonitorEscritores::admitir_escritura(std::unique_lock<std::mutex>& lk, long) {
    // existe una escritora que va esperar
    escritores_esperando++;
    // espera hasta tener acceso exclusivo
    cv_escritores.wait(lk, [&] {
        return escritor_activo == false && lectores_activos == 0;
    });
    // una vez lo tiene, marcamos que existe una escritora activa y ya no está esperando
    escritor_activo = true;
    escritores_esperando--;
}

void MonitorEscritores::liberar_lectura() {
    lectores_activos--;
    // dado que los escritores solo pueden entrar cuando no hay lectores, notificamos solo en ese  momento
    if(lectores_activos == 0) cv_escritores.notify_one();
}

void MonitorEscritores::liberar_escritura() {
    escritor_activo = false; // ya no está activo el escritor
    // si es que hay escritores esperando, los notificamos. si es que no, recien pueden pasar los lectores
    if(escritores_esperando > 0){
        cv_escritores.notify_one();
    } else{
        cv_lectores.notify_all();
    }
}
