#include "Validaciones.h"
#include <regex>

bool Validaciones::cedulaValida(const std::string& c) {
    if (!std::regex_match(c, std::regex("^[0-9]{10}$"))) {
        return false;
    }
    int provincia = (c.at(0) - '0') * 10 + (c.at(1) - '0');
    if (!((provincia >= 1 && provincia <= 24) || provincia == 30)) {
        return false;
    }
    if (c.at(2) - '0' >= 6) {
        return false;
    }
    int suma = 0;
    for (std::size_t i = 0; i < 9; ++i) {
        int d = c.at(i) - '0';
        if (i % 2 == 0) {
            d *= 2;
            if (d > 9) {
                d -= 9;
            }
        }
        suma += d;
    }
    int verificador = (10 - suma % 10) % 10;
    return verificador == c.at(9) - '0';
}

bool Validaciones::nombreValido(const std::string& texto) {
    
    static const std::regex patron(
        "^(?:[A-Za-z]|Á|É|Í|Ó|Ú|Ü|Ñ|á|é|í|ó|ú|ü|ñ)+"
        "(?: (?:[A-Za-z]|Á|É|Í|Ó|Ú|Ü|Ñ|á|é|í|ó|ú|ü|ñ)+)*$");
    return std::regex_match(texto, patron);
}

bool Validaciones::horaValida(const std::string& texto) {
    return std::regex_match(texto, std::regex("^([01][0-9]|2[0-3]):[0-5][0-9]$"));
}

bool Validaciones::nrcValido(const std::string& nrc) {
    return std::regex_match(nrc, std::regex("^[0-9]{5}$"));
}

bool Validaciones::correoValido(const std::string& correo) {
    return std::regex_match(correo, std::regex("^[a-z]+[0-9]*@espe\\.edu\\.ec$"));
}

bool Validaciones::carnetValido(const std::string& carnet) {
    return std::regex_match(carnet, std::regex("^[0-9]{1,9}$"));
}
