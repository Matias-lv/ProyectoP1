#include "Profesor.h"
#include "Franja.h"
Profesor::Profesor() : carnet(0) {}
Profesor::~Profesor() { liberarMaterias(); }
void Profesor::asignarMateria(Materia* m) {
    if (m) {
        materias.insertar(m);
    }
}
bool Profesor::quitarMateria(const std::string& nrc) {
    return materias.eliminar([&](Materia* m) { return m && m->getNrc() == nrc; });
}
bool Profesor::tieneChoque(const Franja* f) const {
    if (!f) {
        return false;
    }
    Nodo<Materia*>* n = materias.getCabeza();
    while (n) {
        Franja* otra = n->getDato()->getFranja();
        if (otra && f->getHoraInicio() < otra->getHoraFin()
            && otra->getHoraInicio() < f->getHoraFin()) {
            return true;
        }
        n = n->getSiguiente();
    }
    return false;
}
void Profesor::liberarMaterias() { materias.vaciar(); }
