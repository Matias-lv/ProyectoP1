#ifndef FRANJA_H
#define FRANJA_H

#include <string>

class Franja {
private:
    int id;
    std::string nombre;
    int horaInicio;
    int horaFin;

public:
    // Siete bloques fijos de 120 minutos desde las 07:00.
    static const int TOTAL_BLOQUES = 7;
    static const int PRIMER_INICIO = 420;
    static const int DURACION = 120;

    static bool esBloqueValido(int inicio, int fin);
    static std::string horaTexto(int minutos);

    Franja(int id = 0, const std::string& nombre = "", int inicio = 0, int fin = 0);
    ~Franja();
    int getId() const { return id; }
    void setId(int v) { id = v; }
    std::string getNombre() const { return nombre; }
    void setNombre(const std::string& v) { nombre = v; }
    int getHoraInicio() const { return horaInicio; }
    void setHoraInicio(int v) { horaInicio = v; }
    int getHoraFin() const { return horaFin; }
    void setHoraFin(int v) { horaFin = v; }
    std::string toString() const;
};

#endif
