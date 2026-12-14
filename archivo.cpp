#include "archivo.h"
#include "Validaciones.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <regex>
#include <sstream>
#include <sys/stat.h>


static bool existeArchivo(const std::string& ruta) {
    struct stat info;
    return stat(ruta.c_str(), &info) == 0;
}

const std::string Archivo::rutaFranjas = "franjas.txt";
const std::string Archivo::rutaDocentes = "docentes.txt";
const std::string Archivo::rutaMaterias = "materias.txt";
const std::string Archivo::rutaRegistros = "registros.txt";
const std::string Archivo::rutaAsignaciones = "asignaciones.txt";

ListaDoble<std::string> Archivo::franjasIgnoradas;
ListaDoble<std::string> Archivo::docentesIgnorados;
ListaDoble<std::string> Archivo::materiasIgnoradas;
ListaDoble<std::string> Archivo::asignacionesIgnoradas;
ListaDoble<std::string> Archivo::registrosIgnorados;
ListaDoble<std::string> Archivo::respaldados;
ListaDoble<std::string> Archivo::bloqueados;

bool Archivo::estaBloqueado(const std::string& ruta) {
    return bloqueados.buscar([&](std::string x) { return x == ruta; }) != nullptr;
}

bool Archivo::abrirLectura(const std::string& ruta, std::ifstream& f) {
    if (!existeArchivo(ruta)) {
        return false;
    }
    f.open(ruta);
    if (!f) {
        std::cout << "ERROR: " << ruta << " existe pero no se pudo leer. "
                  << "No se modificara durante esta ejecucion para no perder sus datos.\n";
        if (!estaBloqueado(ruta)) {
            bloqueados.insertar(ruta);
        }
        return false;
    }
    return true;
}

void Archivo::revisarLectura(const std::string& ruta, const std::ifstream& f) {
    if (f.bad()) {
        std::cout << "ERROR: la lectura de " << ruta << " se interrumpio. "
                  << "No se modificara durante esta ejecucion.\n";
        if (!estaBloqueado(ruta)) {
            bloqueados.insertar(ruta);
        }
    }
}

// Lee una línea quitando el retorno de carro y la marca BOM.
static bool leerLinea(std::ifstream& f, std::string& linea) {
    if (!std::getline(f, linea)) {
        return false;
    }
    if (!linea.empty() && linea.back() == '\r') {
        linea.pop_back();
    }
    if (linea.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        linea.erase(0, 3);
    }
    return true;
}

static Profesor* buscarProfesorLista(const ListaDoble<Profesor*>& lista,
                                     const std::string& cedula) {
    Nodo<Profesor*>* n = lista.buscar([&](Profesor* p) { return p->getCedula() == cedula; });
    return n ? n->getDato() : nullptr;
}

static Materia* buscarMateriaLista(const ListaDoble<Materia*>& lista, const std::string& nrc) {
    Nodo<Materia*>* n = lista.buscar([&](Materia* m) { return m->getNrc() == nrc; });
    return n ? n->getDato() : nullptr;
}

// Acepta HH:MM o HH:MM:SS. Devuelve nullptr si la fecha o la hora no son válidas.
static Tiempo* crearTiempo(const std::string& fecha, const std::string& hora) {
    static const std::regex patronFecha("^([0-9]{1,2})/([0-9]{1,2})/([0-9]{4})$");
    static const std::regex patronHora(
        "^([01]?[0-9]|2[0-3]):([0-5]?[0-9])(?::([0-5]?[0-9]))?$");
    std::smatch f, h;
    if (!std::regex_match(fecha, f, patronFecha) || !std::regex_match(hora, h, patronHora)) {
        return nullptr;
    }
    Fecha dia(std::stoi(f.str(1)), std::stoi(f.str(2)), std::stoi(f.str(3)));
    if (!dia.esValida()) {
        return nullptr;
    }
    int segundos = h.str(3).empty() ? 0 : std::stoi(h.str(3));
    return new Tiempo(std::stoi(h.str(1)), std::stoi(h.str(2)), segundos, dia);
}

void Archivo::ignorar(ListaDoble<std::string>& lista, const std::string& ruta,
                      const std::string& linea) {
    if (linea.empty()) {
        return;
    }
    lista.insertar(linea);
    std::cout << "AVISO: linea no cargada en " << ruta << " (se conserva): " << linea << "\n";
}


void Archivo::respaldar(const std::string& ruta) {
    if (respaldados.buscar([&](std::string x) { return x == ruta; }) != nullptr) {
        return;
    }
    respaldados.insertar(ruta);
    std::ifstream origen(ruta, std::ios::binary);
    if (!origen || origen.peek() == std::ifstream::traits_type::eof()) {
        return;
    }
    std::ofstream destino(ruta + ".bak", std::ios::binary | std::ios::trunc);
    destino << origen.rdbuf();
}


int Archivo::escribir(const std::string& ruta, const std::string& contenido,
                      const ListaDoble<std::string>& ignoradas) {
    if (estaBloqueado(ruta)) {
        std::cout << "AVISO: " << ruta << " no se guardo porque no se pudo leer al iniciar.\n";
        return 0;
    }
    respaldar(ruta);
    std::string temporal = ruta + ".tmp";
    {
        std::ofstream f(temporal, std::ios::trunc);
        if (!f) {
            std::cout << "ERROR: no se pudo crear " << temporal << "\n";
            return 0;
        }
        f << contenido;
        ignoradas.mostrar([&](std::string linea) { f << linea << "\n"; });
        f.flush();
        if (!f.good()) {
            f.close();
            std::remove(temporal.c_str());
            std::cout << "ERROR: fallo la escritura de " << ruta << ". Se conserva el original.\n";
            return 0;
        }
    }
    std::string anterior = ruta + ".old";
    bool existia = existeArchivo(ruta);
    if (existia) {
        std::remove(anterior.c_str());
        if (std::rename(ruta.c_str(), anterior.c_str()) != 0) {
            std::remove(temporal.c_str());
            std::cout << "ERROR: no se pudo reemplazar " << ruta << ". Se conserva el original.\n";
            return 0;
        }
    }
    if (std::rename(temporal.c_str(), ruta.c_str()) != 0) {
        if (existia) {
            std::rename(anterior.c_str(), ruta.c_str());
        }
        std::cout << "ERROR: no se pudo guardar " << ruta << ". Se conserva el original.\n";
        return 0;
    }
    if (existia) {
        std::remove(anterior.c_str());
    }
    return 1;
}

int Archivo::mayorId(const ListaDoble<std::string>& lineas) {
    static const std::regex patron("^(?:RG|FR)?([0-9]{1,6})#.*");
    int mayor = 0;
    lineas.mostrar([&](std::string linea) {
        std::smatch r;
        if (std::regex_match(linea, r, patron) && std::stoi(r.str(1)) > mayor) {
            mayor = std::stoi(r.str(1));
        }
    });
    return mayor;
}

bool Archivo::existenFranjas() {
    return existeArchivo(rutaFranjas);
}

int Archivo::mayorIdFranjaIgnorada() {
    return mayorId(franjasIgnoradas);
}

int Archivo::mayorIdRegistroIgnorado() {
    return mayorId(registrosIgnorados);
}

int Archivo::cargarFranjas(ListaDoble<Franja*>& lista) {
    std::ifstream f;
    if (!abrirLectura(rutaFranjas, f)) {
        return 0;
    }
    static const std::regex patron("^([0-9]{1,6})#([^#]+)#([0-9]{1,4})#([0-9]{1,4})$");
    std::string linea;
    int total = 0;
    while (leerLinea(f, linea)) {
        std::smatch r;
        if (!std::regex_match(linea, r, patron)) {
            ignorar(franjasIgnoradas, rutaFranjas, linea);
            continue;
        }
        int id = std::stoi(r.str(1));
        std::string nombre = r.str(2);
        int inicio = std::stoi(r.str(3));
        int fin = std::stoi(r.str(4));
        bool repetida = lista.buscar([&](Franja* x) {
            return x->getId() == id || x->getNombre() == nombre
                   || (inicio < x->getHoraFin() && x->getHoraInicio() < fin);
        }) != nullptr;
        if (id == 0 || repetida || !Franja::esBloqueValido(inicio, fin)) {
            ignorar(franjasIgnoradas, rutaFranjas, linea);
            continue;
        }
        lista.insertar(new Franja(id, nombre, inicio, fin));
        ++total;
    }
    revisarLectura(rutaFranjas, f);
    return total;
}

int Archivo::guardarFranjas(const ListaDoble<Franja*>& lista) {
    std::ostringstream s;
    lista.mostrar([&](Franja* x) {
        s << x->getId() << "#" << x->getNombre() << "#" << x->getHoraInicio() << "#"
          << x->getHoraFin() << "\n";
    });
    return escribir(rutaFranjas, s.str(), franjasIgnoradas);
}

int Archivo::cargarProfesores(ListaDoble<Profesor*>& lista) {
    std::ifstream f;
    if (!abrirLectura(rutaDocentes, f)) {
        return 0;
    }
    // Formato oficial: cedula#nombre#apellido
    static const std::regex oficial("^([0-9]{10})#([^#]+)#([^#]+)$");
    // Versión anterior: cedula#nombre#apellido#correo#carnet
    static const std::regex conCarnet("^([0-9]{10})#([^#]+)#([^#]+)#[^#]*@[^#]*#([0-9]*)$");
    // Proyecto base: cedula#nombre1#nombre2#apellido1#apellido2#correo
    static const std::regex base(
        "^([0-9]{10})#([^#]+)#([^#]*)#([^#]+)#([^#]*)#[^#]*@[^#]*$");
    std::string linea;
    int total = 0;
    while (leerLinea(f, linea)) {
        std::smatch r;
        std::string cedula, nombre, apellido, carnet;
        if (std::regex_match(linea, r, oficial)) {
            cedula = r.str(1);
            nombre = r.str(2);
            apellido = r.str(3);
        } else if (std::regex_match(linea, r, conCarnet)) {
            cedula = r.str(1);
            nombre = r.str(2);
            apellido = r.str(3);
            carnet = r.str(4);
        } else if (std::regex_match(linea, r, base)) {
            cedula = r.str(1);
            nombre = r.str(2) + (r.str(3).empty() ? "" : " " + r.str(3));
            apellido = r.str(4) + (r.str(5).empty() ? "" : " " + r.str(5));
        }
        if (cedula.empty() || buscarProfesorLista(lista, cedula)
            || !Validaciones::cedulaValida(cedula) || !Validaciones::nombreValido(nombre)
            || !Validaciones::nombreValido(apellido)) {
            ignorar(docentesIgnorados, rutaDocentes, linea);
            continue;
        }
        Profesor* p = new Profesor();
        p->setCedula(cedula);
        p->setNombre(nombre);
        p->setApellido(apellido);
        if (Validaciones::carnetValido(carnet)) {
            p->setCarnet(std::stoi(carnet));
        }
        lista.insertar(p);
        ++total;
    }
    revisarLectura(rutaDocentes, f);
    return total;
}

int Archivo::guardarProfesores(const ListaDoble<Profesor*>& lista) {
    std::ostringstream s;
    lista.mostrar([&](Profesor* p) {
        s << p->getCedula() << "#" << p->getNombre() << "#" << p->getApellido() << "\n";
    });
    return escribir(rutaDocentes, s.str(), docentesIgnorados);
}

int Archivo::cargarMaterias(ListaDoble<Materia*>& lista, ListaDoble<Franja*>& franjas) {
    std::ifstream f;
    if (!abrirLectura(rutaMaterias, f)) {
        return 0;
    }
    static const std::regex patron("^([0-9]{5})#([^#]+)#([0-9]{1,6})$");
    std::string linea;
    int total = 0;
    while (leerLinea(f, linea)) {
        std::smatch r;
        if (!std::regex_match(linea, r, patron) || buscarMateriaLista(lista, r.str(1))) {
            ignorar(materiasIgnoradas, rutaMaterias, linea);
            continue;
        }
        int id = std::stoi(r.str(3));
        Nodo<Franja*>* n = franjas.buscar([&](Franja* x) { return x->getId() == id; });
        if (!n) {
            ignorar(materiasIgnoradas, rutaMaterias, linea);
            continue;
        }
        Materia* m = new Materia();
        m->setNrc(r.str(1));
        m->setNombre(r.str(2));
        m->setFranja(n->getDato());
        lista.insertar(m);
        ++total;
    }
    revisarLectura(rutaMaterias, f);
    return total;
}

int Archivo::guardarMaterias(const ListaDoble<Materia*>& lista) {
    std::ostringstream s;
    lista.mostrar([&](Materia* m) {
        s << m->getNrc() << "#" << m->getNombre() << "#" << m->getFranja()->getId() << "\n";
    });
    return escribir(rutaMaterias, s.str(), materiasIgnoradas);
}

int Archivo::cargarAsignaciones(ListaDoble<Profesor*>& profesores,
                                ListaDoble<Materia*>& materias) {
    std::ifstream f;
    if (!abrirLectura(rutaAsignaciones, f)) {
        return 0;
    }
    static const std::regex patron("^([0-9]{10})#([0-9]{5})$");
    std::string linea;
    int total = 0;
    while (leerLinea(f, linea)) {
        std::smatch r;
        Profesor* p = nullptr;
        Materia* m = nullptr;
        if (std::regex_match(linea, r, patron)) {
            p = buscarProfesorLista(profesores, r.str(1));
            m = buscarMateriaLista(materias, r.str(2));
        }
        if (!p || !m || m->getOcupado() || p->tieneChoque(m->getFranja())) {
            ignorar(asignacionesIgnoradas, rutaAsignaciones, linea);
            continue;
        }
        p->asignarMateria(m);
        m->setOcupado(true);
        ++total;
    }
    revisarLectura(rutaAsignaciones, f);
    return total;
}

int Archivo::guardarAsignaciones(const ListaDoble<Profesor*>& profesores) {
    std::ostringstream s;
    profesores.mostrar([&](Profesor* p) {
        p->getMaterias()->mostrar([&](Materia* m) {
            s << p->getCedula() << "#" << m->getNrc() << "\n";
        });
    });
    return escribir(rutaAsignaciones, s.str(), asignacionesIgnoradas);
}

int Archivo::cargarRegistros(ListaDoble<Registro*>& lista,
                             const ListaDoble<Profesor*>& profesores) {
    std::ifstream f;
    if (!abrirLectura(rutaRegistros, f)) {
        return 0;
    }
    // Formato oficial: id#cedula#nrc#dd/mm/aaaa HH:MM:SS#dd/mm/aaaa HH:MM:SS
    static const std::regex oficial(
        "^([0-9]{1,6})#([0-9]{10})#([0-9]{4,5})#([^# ]+) ([^# ]+)#(?:([^# ]+) ([^# ]+))?$");
    // Versión anterior: id#cedula#nombre#apellido#nrc#fecha#entrada#salida
    static const std::regex anterior(
        "^(?:RG)?([0-9]{1,6})#([0-9]{10})#[^#]*#[^#]*#([0-9]{4,5})#([^#]+)#([^#]+)#([^#]*)$");
    // Proyecto base: id#cedula#nrc#fecha#entrada#salida
    static const std::regex base(
        "^(?:RG)?([0-9]{1,6})#([0-9]{10})#([0-9]{4,5})#([^# ]+)#([^# ]+)#([^# ]*)$");
    std::string linea;
    int total = 0;
    while (leerLinea(f, linea)) {
        std::smatch r;
        std::string cedula, nrc, fechaEntrada, entrada, fechaSalida, salida;
        if (std::regex_match(linea, r, oficial)) {
            fechaEntrada = r.str(4);
            entrada = r.str(5);
            fechaSalida = r.str(6);
            salida = r.str(7);
        } else if (std::regex_match(linea, r, anterior) || std::regex_match(linea, r, base)) {
            fechaEntrada = r.str(4);
            entrada = r.str(5);
            salida = r.str(6);
            fechaSalida = salida.empty() ? "" : fechaEntrada;
        } else {
            ignorar(registrosIgnorados, rutaRegistros, linea);
            continue;
        }
        int id = std::stoi(r.str(1));
        cedula = r.str(2);
        nrc = r.str(3);

        Tiempo* inicio = crearTiempo(fechaEntrada, entrada);
        Tiempo* fin = salida.empty() ? nullptr : crearTiempo(fechaSalida, salida);
        bool repetido = lista.buscar([&](Registro* x) { return x->getId() == id; }) != nullptr;
        // Una salida anterior a la entrada es un dato corrupto: se rechaza (y se conserva la linea).
        bool salidaAntes = inicio && fin
                           && (fin->getFecha() < inicio->getFecha()
                               || (fin->getFecha() == inicio->getFecha()
                                   && fin->aMinutos() * 60 + fin->getSegundo()
                                          < inicio->aMinutos() * 60 + inicio->getSegundo()));
        if (!inicio || (!salida.empty() && !fin) || repetido || salidaAntes) {
            delete inicio;
            delete fin;
            ignorar(registrosIgnorados, rutaRegistros, linea);
            continue;
        }
        Profesor* p = buscarProfesorLista(profesores, cedula);
        Registro* registro = new Registro();
        registro->setId(id);
        registro->setCedula(cedula);
        registro->setNrc(nrc);
        registro->setNombreProfesor(p ? p->getNombre() : "Docente");
        registro->setApellidoProfesor(p ? p->getApellido() : "eliminado");
        registro->setHoraEntrada(inicio);
        registro->setHoraSalida(fin);
        lista.insertar(registro);
        ++total;
    }
    revisarLectura(rutaRegistros, f);
    return total;
}

int Archivo::guardarRegistros(const ListaDoble<Registro*>& lista) {
    std::ostringstream s;
    lista.mostrar([&](Registro* r) {
        s << r->getId() << "#" << r->getCedula() << "#" << r->getNrc() << "#"
          << r->getHoraEntrada()->toString() << "#"
          << (r->getHoraSalida() ? r->getHoraSalida()->toString() : "") << "\n";
    });
    return escribir(rutaRegistros, s.str(), registrosIgnorados);
}