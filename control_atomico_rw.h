#pragma once

#include "comun.h"
#include <atomic>
#include <cstdint>


class ControlAtomicoRW : public ControlRW {
public:
    ControlAtomicoRW() = default;
    ~ControlAtomicoRW() override = default;

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

private:
    std::atomic<std::uint64_t> estado{0};  //palabra de 64 bits para evitar overflow, bits 0-15 lectoras activas, 16 escritora activa, y 17-32 escritoras esperando
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);
    
    //utilidades para calcular los campos dentro de la palabra
    static constexpr std::uint64_t UNO_LECTORAS = 1ull;
    static constexpr std::uint64_t MASCARA_LECTORAS = 0xFFFFull;
    static constexpr std::uint64_t MASCARA_ESPERANDO = 0xFFFFull;
    static constexpr std::uint64_t UNO_ESC_ACTIVA = 1ull << 16;
    static constexpr std::uint64_t UNO_ESPERANDO = 1ull << 17;

    //separacion de la palabra en campos diferenciados
    static std::uint64_t lectoras(std::uint64_t w) { return w & MASCARA_LECTORAS;}
    static bool escritora_activa(std::uint64_t w) { return w & UNO_ESC_ACTIVA;}
    static std::uint64_t esperando(std::uint64_t w) {return w>>17 & MASCARA_ESPERANDO;}

};
