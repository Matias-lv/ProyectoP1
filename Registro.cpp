#include "Registro.h"

Registro::Registro() : id(0), horaEntrada(nullptr), horaSalida(nullptr) {}

Registro::~Registro() {
    delete horaEntrada;
    delete horaSalida;
}

void Registro::setHoraEntrada(Tiempo* v) {
    if (horaEntrada != v) {
        delete horaEntrada;
        horaEntrada = v;
    }
}

void Registro::setHoraSalida(Tiempo* v) {
    if (horaSalida != v) {
        delete horaSalida;
        horaSalida = v;
    }
}
