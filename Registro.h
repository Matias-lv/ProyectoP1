#ifndef REGISTRO_H
#define REGISTRO_H
#include <string>
#include "Tiempo.h"
class Registro {
private:
    int id;
    std::string nrc;
    std::string cedula;
    std::string nombreProfesor;
    std::string apellidoProfesor;
    Tiempo* horaEntrada;
    Tiempo* horaSalida;
public:
    Registro();
    ~Registro();
    int getId() const { return id; }
    void setId(int v) { id = v; }
    std::string getNrc() const { return nrc; }
    void setNrc(const std::string& v) { nrc = v; }
    std::string getCedula() const { return cedula; }
    void setCedula(const std::string& v) { cedula = v; }
    std::string getNombreProfesor() const { return nombreProfesor; }
    void setNombreProfesor(const std::string& v) { nombreProfesor = v; }
    std::string getApellidoProfesor() const { return apellidoProfesor; }
    void setApellidoProfesor(const std::string& v) { apellidoProfesor = v; }
    Tiempo* getHoraEntrada() const { return horaEntrada; }
    void setHoraEntrada(Tiempo* v);
    Tiempo* getHoraSalida() const { return horaSalida; }
    void setHoraSalida(Tiempo* v);
};
#endif
