#ifndef FECHA_H
#define FECHA_H
#include <string>

class Fecha {
private:
    int dia, mes, anio;
    long long aDias() const;
    static Fecha desdeDias(long long dias);
public:
    Fecha(int dia = 1, int mes = 1, int anio = 1970);
    int getDia() const { return dia; }
    int getMes() const { return mes; }
    int getAnio() const { return anio; }
    void setDia(int v) { dia = v; }
    void setMes(int v) { mes = v; }
    void setAnio(int v) { anio = v; }
    bool esValida() const;
    int diaSemana() const;
    Fecha sumarDias(int n) const;
    Fecha restarDias(int n) const { return sumarDias(-n); }
    std::string toString() const;
    bool operator==(const Fecha& o) const;
    bool operator<(const Fecha& o) const;
};
#endif
