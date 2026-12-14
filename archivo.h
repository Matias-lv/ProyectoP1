#ifndef ARCHIVO_H
#define ARCHIVO_H

#include <fstream>
#include <string>
#include "ListaDoble.h"
#include "Profesor.h"
#include "Materia.h"
#include "Registro.h"
#include "Franja.h"

class Archivo {
private:
    static const std::string rutaFranjas;
    static const std::string rutaDocentes;
    static const std::string rutaMaterias;
    static const std::string rutaRegistros;
    static const std::string rutaAsignaciones;

    
    static ListaDoble<std::string> franjasIgnoradas;
    static ListaDoble<std::string> docentesIgnorados;
    static ListaDoble<std::string> materiasIgnoradas;
    static ListaDoble<std::string> asignacionesIgnoradas;
    static ListaDoble<std::string> registrosIgnorados;

    static ListaDoble<std::string> respaldados;
    
    static ListaDoble<std::string> bloqueados;

    
    static bool abrirLectura(const std::string& ruta, std::ifstream& f);
    // Marca como bloqueado un archivo cuya lectura se interrumpio por un error.
    static void revisarLectura(const std::string& ruta, const std::ifstream& f);
    static bool estaBloqueado(const std::string& ruta);

    static void ignorar(ListaDoble<std::string>& lista, const std::string& ruta,
                        const std::string& linea);
    static void respaldar(const std::string& ruta);
    static int escribir(const std::string& ruta, const std::string& contenido,
                        const ListaDoble<std::string>& ignoradas);
    static int mayorId(const ListaDoble<std::string>& lineas);

public:
    static bool existenFranjas();
    static int mayorIdFranjaIgnorada();
    static int mayorIdRegistroIgnorado();

    static int cargarFranjas(ListaDoble<Franja*>& lista);
    static int guardarFranjas(const ListaDoble<Franja*>& lista);
    static int cargarProfesores(ListaDoble<Profesor*>& lista);
    static int guardarProfesores(const ListaDoble<Profesor*>& lista);
    static int cargarMaterias(ListaDoble<Materia*>& lista, ListaDoble<Franja*>& franjas);
    static int guardarMaterias(const ListaDoble<Materia*>& lista);
    static int cargarAsignaciones(ListaDoble<Profesor*>& profesores,
                                  ListaDoble<Materia*>& materias);
    static int guardarAsignaciones(const ListaDoble<Profesor*>& profesores);
    static int cargarRegistros(ListaDoble<Registro*>& lista,
                               const ListaDoble<Profesor*>& profesores);
    static int guardarRegistros(const ListaDoble<Registro*>& lista);
};

#endif
