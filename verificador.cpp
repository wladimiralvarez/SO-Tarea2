#include "verificador.h"
#include <iostream>

ResultadoVerificacion verificar_traza(const std::vector<AnotacionTraza>& traza, Politica politica) {
    ResultadoVerificacion r;
    // se informa solo el primer incumplimiento
    auto incumplir = [&r](long i, const char* regla) {
        if (r.ok) {
            r.ok = false;
            r.anotacion = i;
            r.regla = regla;
        }
    };

    long lect_activas = 0, esc_activas = 0;
    long lect_pendientes = 0, esc_pendientes = 0;
    long entradas = 0;            
    long entra_inmediato = -1;    
    int hebra_inmediata = -1;

    const long n = static_cast<long>(traza.size());
    for (long i = 0; i < n; ++i) {
        const AnotacionTraza& a = traza[i];
        const bool lectora = a.tipo == Tipo::Lectora;

        if (i == entra_inmediato &&
            !(a.accion == Accion::Entra && lectora && a.hebra == hebra_inmediata))
            incumplir(i, "Lectores: una lectora que pide sin escritora activa entra en la anotación siguiente");

        switch (a.accion) {
        case Accion::Pide:
            if (lectora) {
                if (politica == Politica::Escritores && esc_pendientes > 0) r.evidencia++;
                if (politica == Politica::Lectores && esc_activas == 0) {
                    entra_inmediato = i + 1;
                    hebra_inmediata = a.hebra;
                }
                lect_pendientes++;
            } else {
                esc_pendientes++;
            }
            break;

        case Accion::Entra:
            if (politica == Politica::Fifo && a.turno != entradas)
                incumplir(i, "FIFO: el k-ésimo Entra corresponde al turno k");
            entradas++;

            if (lectora) {
                if (lect_pendientes == 0) incumplir(i, "traza mal formada: Entra sin Pide");
                if (esc_activas > 0) incumplir(i, "Todas: una lectora entra sin escritora activa");
                if (politica == Politica::Escritores && esc_pendientes > 0)
                    incumplir(i, "Escritores: una lectora entra sin escritoras pendientes");
                if (politica == Politica::Lectores && esc_pendientes > 0) r.evidencia++;
                if (politica == Politica::Fifo && lect_activas > 0) r.evidencia++;
                lect_pendientes--;
                lect_activas++;
            } else {
                if (esc_pendientes == 0) incumplir(i, "traza mal formada: Entra sin Pide");
                if (lect_activas > 0 || esc_activas > 0)
                    incumplir(i, "Todas: una escritora entra sin lectoras ni escritora activas");
                if (politica == Politica::Lectores && lect_pendientes > 0)
                    incumplir(i, "Lectores: una escritora entra sin lectoras pendientes");
                esc_pendientes--;
                esc_activas++;
            }
            break;

        case Accion::Sale:
            if (lectora) {
                if (lect_activas == 0) incumplir(i, "traza mal formada: Sale sin Entra");
                lect_activas--;
            } else {
                if (esc_activas == 0) incumplir(i, "traza mal formada: Sale sin Entra");
                esc_activas--;
            }
            break;
        }
    }

    if (entra_inmediato == n)
        incumplir(n, "Lectores: una lectora que pide sin escritora activa entra en la anotación siguiente");
    if (lect_activas != 0 || esc_activas != 0 || lect_pendientes != 0 || esc_pendientes != 0)
        incumplir(n, "traza incompleta: quedan solicitudes sin terminar");

    return r;
}
void ver_traza(const std::vector<AnotacionTraza>& traza){
    
    const long n = static_cast<long>(traza.size());
    for (long i = 0; i < n; ++i) {
        const AnotacionTraza& a = traza[i];
        const bool lectora = a.tipo == Tipo::Lectora;
        std::cout << "Hebra " << a.hebra << " ";
        if(lectora){
            std::cout << "lectora ";
        } else{
            std::cout << "escritora ";
        }
        switch (a.accion) {
        case Accion::Pide:
            std::cout << "pide entrar ";
            break;

        case Accion::Entra:
            std::cout << "entra ";
            break;

        case Accion::Sale:
            std::cout << "sale ";
            break;
        }
        std::cout << "\n";
    }
}
