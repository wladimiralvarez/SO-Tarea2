#pragma once

#include "comun.h"


class ControlAtomicoRW : public ControlRW {
public:
    ControlAtomicoRW() = default;
    ~ControlAtomicoRW() override = default;

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

private:
    // TODO R9: Definir palabra de estado std::atomic<std::uint64_t>,
    // static_assert(is_always_lock_free) y máscaras/desplazamientos de bits.
};