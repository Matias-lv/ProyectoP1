#ifndef MATERIA_H
#define MATERIA_H
#include <string>
class Franja;
class Materia {
private:
    std::string nrc;
    std::string nombre;
    Franja* franja;
    bool ocupado;
public:
    Materia();
    ~Materia();
    std::string getNrc() const { return nrc; }
    void setNrc(const std::string& v) { nrc = v; }
    std::string getNombre() const { return nombre; }
    void setNombre(const std::string& v) { nombre = v; }
    Franja* getFranja() const { return franja; }
    void setFranja(Franja* v) { franja = v; }
    bool getOcupado() const { return ocupado; }
    void setOcupado(bool v) { ocupado = v; }
};
#endif
