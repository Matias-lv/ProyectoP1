#include "Fecha.h"

Fecha::Fecha(int d, int m, int a) : dia(d), mes(m), anio(a) {}

bool Fecha::esValida() const {
    if (anio < 1 || mes < 1 || mes > 12 || dia < 1) {
        return false;
    }
    int diasMes = 31;
    if (mes == 4 || mes == 6 || mes == 9 || mes == 11) {
        diasMes = 30;
    } else if (mes == 2) {
        bool bisiesto = anio % 4 == 0 && (anio % 100 != 0 || anio % 400 == 0);
        diasMes = bisiesto ? 29 : 28;
    }
    return dia <= diasMes;
}

long long Fecha::aDias() const {
    int y = anio - (mes <= 2);
    long long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = static_cast<unsigned>(y - era * 400);
    unsigned doy = (153 * (mes + (mes > 2 ? -3 : 9)) + 2) / 5 + dia - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long long>(doe) - 719468;
}

Fecha Fecha::desdeDias(long long z) {
    z += 719468;
    long long era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = static_cast<unsigned>(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = static_cast<long long>(yoe) + era * 400;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    unsigned d = doy - (153 * mp + 2) / 5 + 1;
    unsigned m = mp < 10 ? mp + 3 : mp - 9;
    return Fecha(static_cast<int>(d), static_cast<int>(m), static_cast<int>(y + (m <= 2)));
}

int Fecha::diaSemana() const { return static_cast<int>(((aDias() + 4) % 7 + 7) % 7); }
Fecha Fecha::sumarDias(int n) const { return desdeDias(aDias() + n); }
std::string Fecha::toString() const {
    auto dos = [](int x) { return (x < 10 ? "0" : "") + std::to_string(x); };
    return dos(dia) + "/" + dos(mes) + "/" + std::to_string(anio);
}
bool Fecha::operator==(const Fecha& o) const { return dia == o.dia && mes == o.mes && anio == o.anio; }
bool Fecha::operator<(const Fecha& o) const {
    if (anio != o.anio) return anio < o.anio;
    if (mes != o.mes) return mes < o.mes;
    return dia < o.dia;
}
