#ifndef VALIDACIONES_H
#define VALIDACIONES_H

#include <string>

class Validaciones {
public:
    static bool cedulaValida(const std::string& c);
    static bool nombreValido(const std::string& texto);
    static bool horaValida(const std::string& texto);
    static bool nrcValido(const std::string& nrc);
    static bool correoValido(const std::string& correo);
    static bool carnetValido(const std::string& carnet);
};

#endif
