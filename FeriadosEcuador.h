#ifndef FERIADOSECUADOR_H_INCLUDED
#define FERIADOSECUADOR_H_INCLUDED

#include "Fecha.h"
#include <string>
#include "ListaDoble.h"


// Un feriado ya trasladado, con su nombre y la fecha conmemorativa original.
struct FeriadoInfo {
    Fecha fecha;      // día de descanso efectivo
    std::string nombre;
    Fecha original;   // fecha conmemorativa

    bool trasladado() const { return !(fecha == original); }
    bool operator<(const FeriadoInfo& o) const { return fecha < o.fecha; }
};

class FeriadosEcuador {
public:
    // Feriados nacionales del año, ordenados por fecha de descanso.
    static void obtener(int anio, ListaDoble<FeriadoInfo>& lista);

    // true si la fecha es un día de descanso por feriado nacional.
    static bool esFeriado(const Fecha& f);

private:
    static Fecha pascua(int anio);
    static Fecha aplicarTraslado(const Fecha&);
    static bool esNoMovible(const Fecha&);
};

#endif 