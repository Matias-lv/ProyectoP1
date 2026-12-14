#ifndef PROFESOR_H
#define PROFESOR_H
#include <string>
#include "Persona.h"
#include "Materia.h"
#include "ListaDoble.h"
class Profesor : public Persona {
private:
    ListaDoble<Materia*> materias;
    std::string correo;
    int carnet;
public:
    Profesor();
    ~Profesor();
    std::string getCorreo() const { return correo; }
    void setCorreo(const std::string& v) { correo = v; }
    int getCarnet() const { return carnet; }
    void setCarnet(int v) { carnet = v; }
    ListaDoble<Materia*>* getMaterias() { return &materias; }
    void asignarMateria(Materia* materia);
    bool quitarMateria(const std::string& nrc);
    bool tieneChoque(const class Franja* franja) const;
    void liberarMaterias();
};
#endif
