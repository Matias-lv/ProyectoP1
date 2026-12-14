#ifndef PERSONA_H
#define PERSONA_H
#include <string>
class Persona {
private:
    std::string cedula;
    std::string nombre;
    std::string apellido;
public:
    Persona();
    virtual ~Persona();
    std::string getCedula() const;
    void setCedula(const std::string& v);
    std::string getNombre() const;
    void setNombre(const std::string& v);
    std::string getApellido() const;
    void setApellido(const std::string& v);
};
#endif
