#include "Franja.h"

bool Franja::esBloqueValido(int inicio, int fin) {
    int desde = inicio - PRIMER_INICIO;
    return desde >= 0 && desde % DURACION == 0 && desde / DURACION < TOTAL_BLOQUES
           && fin == inicio + DURACION;
}

std::string Franja::horaTexto(int minutos) {
    int h = minutos / 60;
    int m = minutos % 60;
    std::string a = h < 10 ? "0" : "";
    std::string b = m < 10 ? "0" : "";
    return a + std::to_string(h) + ":" + b + std::to_string(m);
}

Franja::Franja(int i, const std::string& n, int hi, int hf)
    : id(i), nombre(n), horaInicio(hi), horaFin(hf) {}

Franja::~Franja() = default;

std::string Franja::toString() const {
    return nombre + " (" + horaTexto(horaInicio) + " - " + horaTexto(horaFin) + ")";
}
