#pragma once

#include <vector>

enum class Politica { Lectores, Escritores, Fifo };
enum class Tipo { Lectora, Escritora };
enum class Accion { Pide, Entra, Sale };

struct AnotacionTraza {
    int hebra;      // identificador logico de la hebra
    Tipo tipo;
    Accion accion;
    long turno;     // turno FIFO, -1 en las otras políticas
};

// interfaz común del monitor 
class ControlRW {
public:
    virtual ~ControlRW() = default;
    virtual void entrar_lectura() = 0;
    virtual void salir_lectura() = 0;
    virtual void entrar_escritura() = 0;
    virtual void salir_escritura() = 0;
};

// intentos de admisión fallidos de una hebra en modo atomic 
struct FallosAdmision {
    long ocupado = 0;
    long escritoras_esperando = 0;
    long cas = 0;
};

// Cada hebra asigna su id al comenzar
extern thread_local int id_hebra;

// ControlAtomicoRW suma aquí sus fallos, rw.cpp los reune tras los join
extern thread_local FallosAdmision fallos_hebra;
