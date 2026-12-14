#ifndef TIEMPO_H
#define TIEMPO_H
#include <string>
#include "Fecha.h"
class Tiempo {
private:
    int hora, minuto, segundo;
    Fecha fecha;
public:
    Tiempo(int h = 0, int m = 0, int s = 0, const Fecha& f = Fecha());
    ~Tiempo();
    int getHora() const { return hora; }
    void setHora(int v) { hora = v; }
    int getMinuto() const { return minuto; }
    void setMinuto(int v) { minuto = v; }
    int getSegundo() const { return segundo; }
    void setSegundo(int v) { segundo = v; }
    Fecha getFecha() const { return fecha; }
    void setFecha(const Fecha& v) { fecha = v; }
    std::string toString() const;
    int aMinutos() const { return hora * 60 + minuto; }
};
#endif
