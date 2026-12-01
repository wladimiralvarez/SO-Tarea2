    #include "monitor_lectores.h"

    // TODO R3

    void MonitorLectores::admitir_lectura(std::unique_lock<std::mutex>& lk, long) {
        // Llevamos la cuenta de los lectores que esperan
        lectores_esperando++;
        // pueden entrar muchos lectores simpre y cuando no haya un escritor escribiendo.
        cv_lectores.wait(lk, [&] {
            return !escritor_activo;
                
        });
        lectores_esperando--;
        lectores_activos++;

    }

    void MonitorLectores::admitir_escritura(std::unique_lock<std::mutex>& lk, long) {
        // si no hay otro escritor escribiendo y ningun lector esperando o activo, puede entrar a escribir un escritor.
        cv_escritores.wait(lk, [&] {
            return !escritor_activo && lectores_esperando == 0 && lectores_activos == 0;
                
        });
        escritor_activo = true;
    }

    void MonitorLectores::liberar_lectura() {
        lectores_activos--;
        // una vez que no hay ningun lector esperando y ninguno activo, se notifica a un escritor.
        if(lectores_esperando == 0 && lectores_activos == 0) cv_escritores.notify_one(); 
    }

    void MonitorLectores::liberar_escritura() {
        // al liberarse una escritura pueden entrar todos los lectores, si ya no hay lectores esperando ni escribiendo
        // despertamos a un escritor.
        escritor_activo = false;
        if (lectores_esperando > 0) {
            cv_lectores.notify_all();
        } else if (lectores_activos == 0) {
            cv_escritores.notify_one();
        }

        
        
    }
