#include "Tiempo.h"

static std::string dosDigitos(int valor) {
    return (valor < 10 ? "0" : "") + std::to_string(valor);
}

Tiempo::Tiempo(int h, int m, int s, const Fecha& f)
    : hora(h), minuto(m), segundo(s), fecha(f) {}

Tiempo::~Tiempo() = default;

std::string Tiempo::toString() const {
    return fecha.toString() + " " + dosDigitos(hora) + ":" + dosDigitos(minuto) + ":"
           + dosDigitos(segundo);
}
