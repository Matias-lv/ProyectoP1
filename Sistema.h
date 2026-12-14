#ifndef SISTEMA_H
#define SISTEMA_H
#include <string>
#include "ListaDoble.h"
#include "Profesor.h"
#include "Materia.h"
#include "Franja.h"
#include "Registro.h"
#include "Tiempo.h"
#include "FeriadosEcuador.h"
#include "ArbolRojoNegro.h"
#include "TablaHash.h"

class Sistema {
private:
    ListaDoble<Profesor*> profesores;
    ListaDoble<Materia*> materias;
    ListaDoble<Registro*> registros;
    ListaDoble<Franja*> franjas;
    int contadorRegistros;
    int contadorFranjas;
    int minutosSimulados;
    Fecha fechaSimulada;
    bool fechaEstaSimulada;
    ArbolRojoNegro<Profesor*> indiceProfesores;
    TablaHash<Profesor*> tablaProfesores;
    TablaHash<Materia*> tablaMaterias;
    TablaHash<Registro*> tablaRegistros;
    TablaHash<Franja*> tablaFranjas;

    int leerEntero(const std::string& mensaje, int minimo, int maximo);
    std::string leerHora(const std::string& mensaje);
    int minutosActuales();
    Tiempo* ahora();
    std::string minutosAHora(int minutos) const;
    Franja* buscarFranja(int id) const;
    Profesor* buscarProfesor(const std::string& cedula) const;
    Materia* buscarMateria(const std::string& nrc) const;
    Registro* buscarRegistro(int id) const;
    std::string generarCorreo(Profesor* p) const;
    bool tieneRegistrosNrc(const std::string& nrc) const;
    bool tieneRegistrosFranja(const Franja* f) const;
    Materia* materiaEnVentana(Profesor* p, bool entrada);
    Registro* registroPendiente(const std::string& cedula) const;
    void imprimirRegistro(const Registro* r) const;
    void guardarTodo();
    void reconstruirIndices();
    void buscarProfesorArbolMenu() const;
    void mostrarArbolProfesores() const;
    void mostrarTablaHash() const;
    void crearFranjasIniciales();
    bool franjaEnUso(const Franja* f) const;
    Franja* pedirFranja();
    bool fechaPermiteAsistencia(const Fecha& hoy) const;
    Profesor* pedirDocente() const;
    void mostrarHistorialProfesor(const std::string& cedula) const;
    void mostrarRegistrosOrdenados() const;

    void agregarProfesor();
    void eliminarProfesor();
    void buscarProfesorMenu() const;
    void mostrarProfesores() const;
    void ordenarProfesores() const;
    void asignarMateria();
    void gestionDocentes();

    void agregarMateria();
    void eliminarMateria();
    void buscarMateriaMenu() const;
    void mostrarMaterias() const;
    void ordenarMaterias() const;
    void cambiarNombreMateria();
    void gestionMateria();

    void agregarFranja();
    void modificarFranja();
    void eliminarFranja();
    void buscarFranjaMenu();
    void mostrarFranjas() const;
    void ordenarFranjas() const;
    void gestionFranja();

    void registrarEntrada();
    void registrarSalida();
    void cerrarSalidaPendiente();
    void buscarRegistroMenu();
    void filtrarRegistrosFechas() const;
    void eliminarRegistro();
    void ordenarRegistrosPorId() const;
    void gestionRegistro();

    void simularHora();
    void mostrarFeriadosAnio();
    void mostrarCalendarioMes();

public:
    Sistema();
    ~Sistema();
    void menu();
};
#endif
