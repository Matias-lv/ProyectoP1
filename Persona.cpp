#include "Persona.h"
Persona::Persona() {}
Persona::~Persona() {}
std::string Persona::getCedula() const { return cedula; }
void Persona::setCedula(const std::string& v) { cedula = v; }
std::string Persona::getNombre() const { return nombre; }
void Persona::setNombre(const std::string& v) { nombre = v; }
std::string Persona::getApellido() const { return apellido; }
void Persona::setApellido(const std::string& v) { apellido = v; }
