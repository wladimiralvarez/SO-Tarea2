#include <time.h>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include "comun.h"
#include "control_atomico_rw.h"
#include "monitor_rw.h"
#include "verificador.h"

using Reloj = std::chrono::steady_clock;

struct Registro {
    long version = 0;
    long doble_version = 0;
};

struct Config {
    bool atomico = false;
    Politica politica = Politica::Lectores;
    long L = 0, E = 0, K = 0;
    long dur_lec_us = 0, dur_esc_us = 0;
    bool con_traza = true;
};

// contadores de diagnóstico, separados del estado de admisión
struct Diagnostico {
    std::atomic<int> lectoras_dentro{0};
    std::atomic<int> escritoras_dentro{0};
    std::atomic<int> max_lectoras{0};
    std::atomic<long> incumplimientos_exclusion{0};
};

// lo escribe solo su hebra y se lee después de los join
struct ResultadoHebra {
    long inconsistencias = 0;
    long long espera_total_ns = 0;
    long long espera_max_ns = 0;
    FallosAdmision fallos;
};

static const char* nombre_politica(Politica p) {
    switch (p) {
        case Politica::Lectores:   return "lectores";
        case Politica::Escritores: return "escritores";
        case Politica::Fifo:       return "fifo";
    }
    return "?";
}

static void mostrar_uso() {
    std::cerr << "uso: ./rw <cond|atomic> <lectores|escritores|fifo> <L> <E> <K>"
                 " <dur_lec_us> <dur_esc_us> [notraza]\n";
}

static bool fallar(const std::string& mensaje) {
    std::cerr << "error: " << mensaje << "\n";
    mostrar_uso();
    return false;
}

// acepta solo enteros completos, sin desborde y >= minimo
static bool leer_entero(const char* texto, long minimo, long& valor) {
    errno = 0;
    char* fin = nullptr;
    long v = std::strtol(texto, &fin, 10);
    if (errno == ERANGE || fin == texto || *fin != '\0' || v < minimo) return false;
    valor = v;
    return true;
}

static bool leer_config(int argc, char* argv[], Config& c) {
    if (argc != 8 && argc != 9) return fallar("cantidad de argumentos incorrecta");

    std::string modo = argv[1];
    if (modo == "cond") c.atomico = false;
    else if (modo == "atomic") c.atomico = true;
    else return fallar("modo desconocido: " + modo);

    std::string politica = argv[2];
    if (politica == "lectores") c.politica = Politica::Lectores;
    else if (politica == "escritores") c.politica = Politica::Escritores;
    else if (politica == "fifo") c.politica = Politica::Fifo;
    else return fallar("política desconocida: " + politica);

    if (c.atomico && c.politica != Politica::Escritores)
        return fallar("el modo atomic solo implementa la política escritores");

    if (!leer_entero(argv[3], 1, c.L)) return fallar("L debe ser un entero >= 1");
    if (!leer_entero(argv[4], 1, c.E)) return fallar("E debe ser un entero >= 1");
    if (!leer_entero(argv[5], 1, c.K)) return fallar("K debe ser un entero >= 1");
    if (!leer_entero(argv[6], 0, c.dur_lec_us)) return fallar("dur_lec_us debe ser un entero >= 0");
    if (!leer_entero(argv[7], 0, c.dur_esc_us)) return fallar("dur_esc_us debe ser un entero >= 0");

    // Se revisan por separado para que L + E no se desborde
    if (c.L > 1000 || c.E > 1000 || c.L + c.E > 1000) return fallar("se exige L + E <= 1000");

    if (c.K > LONG_MAX / (2 * c.E) || c.K > LONG_MAX / (c.L + c.E))
        return fallar("2EK o (L+E)K no caben en un long");

    if (argc == 9) {
        if (std::strcmp(argv[8], "notraza") != 0) return fallar("el último argumento opcional solo puede ser notraza");
        c.con_traza = false;
    }
    return true;
}

static double tiempo_cpu_ms() {
    timespec ts;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6;
}

static void pausar(long us) {
    if (us > 0) std::this_thread::sleep_for(std::chrono::microseconds(us));
}

// con seq_cst, si una lectora y una escritora coinciden, al menos una ve a la otra
static void marcar_lectora(Diagnostico& d) {
    int dentro = ++d.lectoras_dentro;
    int previo = d.max_lectoras.load();
    while (dentro > previo && !d.max_lectoras.compare_exchange_weak(previo, dentro)) {}
    if (d.escritoras_dentro.load() != 0) d.incumplimientos_exclusion++;
}

static void marcar_escritora(Diagnostico& d) {
    int dentro = ++d.escritoras_dentro;
    if (dentro != 1 || d.lectoras_dentro.load() != 0) d.incumplimientos_exclusion++;
}

static void ejecutar_hebra(int id, Tipo tipo, const Config& c, ControlRW& control,
                           Registro& reg, Diagnostico& diag, ResultadoHebra& res) {
    id_hebra = id;

    for (long op = 0; op < c.K; ++op) {
        auto inicio = Reloj::now();
        if (tipo == Tipo::Lectora) control.entrar_lectura();
        else control.entrar_escritura();
        long long espera = std::chrono::duration_cast<std::chrono::nanoseconds>(Reloj::now() - inicio).count();
        res.espera_total_ns += espera;
        res.espera_max_ns = std::max(res.espera_max_ns, espera);

        // la pausa va entre ambos campos para que una superposición deje el registro inconsistente
        if (tipo == Tipo::Lectora) {
            marcar_lectora(diag);
            long version = reg.version;
            pausar(c.dur_lec_us);
            long doble = reg.doble_version;
            if (doble != 2 * version) res.inconsistencias++;
            diag.lectoras_dentro--;
            control.salir_lectura();
        } else {
            marcar_escritora(diag);
            reg.version++;
            pausar(c.dur_esc_us);
            reg.doble_version = 2 * reg.version;
            diag.escritoras_dentro--;
            control.salir_escritura();
        }
    }

    res.fallos = fallos_hebra;
}

static double ns_a_us(long long ns) { return ns / 1e3; }

int main(int argc, char* argv[]) {
    Config c;
    if (!leer_config(argc, argv, c)) return 1;

    std::unique_ptr<ControlRW> control;
    MonitorRW* monitor = nullptr;
    if (c.atomico) {
        control = std::make_unique<ControlAtomicoRW>();
    } else {
        auto m = crear_monitor(c.politica, c.con_traza);
        monitor = m.get();
        control = std::move(m);
    }

    Registro reg;
    Diagnostico diag;
    const long total = c.L + c.E;
    std::vector<ResultadoHebra> resultados(total);
    std::vector<std::thread> hebras;
    hebras.reserve(total);

    // desde antes de crear las hebras hasta el último join
    auto pared_inicio = Reloj::now();
    double cpu_inicio = tiempo_cpu_ms();

    bool creacion_ok = true;
    for (long i = 0; i < total; ++i) {
        Tipo tipo = i < c.L ? Tipo::Lectora : Tipo::Escritora;
        try {
            hebras.emplace_back(ejecutar_hebra, static_cast<int>(i), tipo, std::cref(c),
                                std::ref(*control), std::ref(reg), std::ref(diag), std::ref(resultados[i]));
        } catch (const std::system_error& e) {
            std::cerr << "error: no se pudo crear la hebra " << i << ": " << e.what() << "\n";
            creacion_ok = false;
            break;
        }
    }
    for (auto& h : hebras) h.join();
    if (!creacion_ok) return 1;

    double pared_ms = std::chrono::duration<double, std::milli>(Reloj::now() - pared_inicio).count();
    double cpu_ms = tiempo_cpu_ms() - cpu_inicio;

    long inconsistencias = 0;
    long long espera_lec_total = 0, espera_lec_max = 0;
    long long espera_esc_total = 0, espera_esc_max = 0;
    FallosAdmision fallos;
    for (long i = 0; i < total; ++i) {
        const ResultadoHebra& r = resultados[i];
        inconsistencias += r.inconsistencias;
        if (i < c.L) {
            espera_lec_total += r.espera_total_ns;
            espera_lec_max = std::max(espera_lec_max, r.espera_max_ns);
        } else {
            espera_esc_total += r.espera_total_ns;
            espera_esc_max = std::max(espera_esc_max, r.espera_max_ns);
        }
        fallos.ocupado += r.fallos.ocupado;
        fallos.escritoras_esperando += r.fallos.escritoras_esperando;
        fallos.cas += r.fallos.cas;
    }

    const long lecturas = c.L * c.K;
    const long escrituras = c.E * c.K;
    const long incumplimientos = diag.incumplimientos_exclusion.load();
    const bool correcto = reg.version == escrituras && reg.doble_version == 2 * escrituras &&
                          inconsistencias == 0 && incumplimientos == 0;

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "modo=" << (c.atomico ? "atomic" : "cond") << "\n"
              << "politica=" << nombre_politica(c.politica) << "\n"
              << "L=" << c.L << " E=" << c.E << " K=" << c.K << "\n"
              << "operaciones=" << lecturas + escrituras
              << " lecturas=" << lecturas << " escrituras=" << escrituras << "\n"
              << "version_final=" << reg.version << " esperado=" << escrituras << "\n"
              << "doble_version_final=" << reg.doble_version << " esperado=" << 2 * escrituras << "\n"
              << "inconsistencias=" << inconsistencias << "\n"
              << "incumplimientos_exclusion=" << incumplimientos << "\n"
              << "max_lectoras_simultaneas=" << diag.max_lectoras.load() << "\n"
              << "tiempo_pared_ms=" << pared_ms << "\n"
              << "tiempo_cpu_ms=" << cpu_ms << "\n"
              << "espera_lectoras_prom_us=" << ns_a_us(espera_lec_total) / lecturas
              << " espera_lectoras_max_us=" << ns_a_us(espera_lec_max) << "\n"
              << "espera_escritoras_prom_us=" << ns_a_us(espera_esc_total) / escrituras
              << " espera_escritoras_max_us=" << ns_a_us(espera_esc_max) << "\n"
              << "correcto=" << (correcto ? "SI" : "NO") << "\n";

    if (c.atomico) {
        std::cout << "fallos_ocupado=" << fallos.ocupado << "\n"
                  << "fallos_escritoras_esperando=" << fallos.escritoras_esperando << "\n"
                  << "fallos_cas=" << fallos.cas << "\n";
    } else if (c.con_traza) {
        ResultadoVerificacion v = verificar_traza(monitor->obtener_traza(), c.politica);
        std::cout << "politica_ok=" << (v.ok ? "SI" : "NO") << "\n"
                  << "evidencia=" << v.evidencia << "\n";
        if (!v.ok) std::cout << "regla_incumplida: anotación " << v.anotacion << ": " << v.regla << "\n";
        std::cout << "Traza :" << std::endl;
        // ver_traza(monitor->obtener_traza());
    }

    return correcto ? 0 : 2;
}
