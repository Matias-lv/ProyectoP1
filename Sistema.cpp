#include "Sistema.h"
#include "Teclado.h"
#include "Validaciones.h"
#include "archivo.h"
#include "Ordenamiento.h"
#include "VisorArbol.h"
#include <ctime>
#include <iostream>
#include <string>

static const Fecha INICIO_PERIODO(21, 9, 2026);
static const Fecha FIN_PERIODO(12, 2, 2027);
static const int TOLERANCIA = 10;

// Reemplaza tildes y ñ por letras simples y pasa a minúsculas (para el correo).
static std::string normalizarCorreo(std::string s) {
    auto cambiar = [&](const std::string& desde, const std::string& hacia) {
        std::size_t p = 0;
        while ((p = s.find(desde, p)) != std::string::npos) {
            s.replace(p, desde.size(), hacia);
            p += hacia.size();
        }
    };
    cambiar("á", "a");
    cambiar("é", "e");
    cambiar("í", "i");
    cambiar("ó", "o");
    cambiar("ú", "u");
    cambiar("ü", "u");
    cambiar("ñ", "n");
    cambiar("Á", "a");
    cambiar("É", "e");
    cambiar("Í", "i");
    cambiar("Ó", "o");
    cambiar("Ú", "u");
    cambiar("Ü", "u");
    cambiar("Ñ", "n");
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return s;
}

static std::string primeraLetra(const std::string& palabra) {
    if (palabra.empty()) {
        return "";
    }
    unsigned char c = static_cast<unsigned char>(palabra.front());
    return palabra.substr(0, c < 0x80 ? 1 : 2);
}

static int aNumero(const std::string& texto) {
    try {
        return std::stoi(texto);
    } catch (const std::exception&) {
        return 0;
    }
}

static std::string nombreCompleto(const Profesor* p) {
    return p->getNombre() + " " + p->getApellido();
}

static void imprimirMateria(const Materia* m) {
    std::cout << m->getNrc() << " | " << m->getNombre() << " | " << m->getFranja()->toString()
              << " | " << (m->getOcupado() ? "Ocupada" : "Disponible") << "\n";
}

static void imprimirDocente(Profesor* p) {
    std::cout << p->getCedula() << " | " << nombreCompleto(p) << " | " << p->getCorreo() << "\n";
    p->getMaterias()->mostrar([](Materia* m) {
        std::cout << "   NRC " << m->getNrc() << " | " << m->getNombre() << " | "
                  << m->getFranja()->toString() << "\n";
    });
}

Sistema::Sistema()
    : contadorRegistros(0),
      contadorFranjas(0),
      minutosSimulados(-1),
      fechaSimulada(INICIO_PERIODO),
      fechaEstaSimulada(false),
      indiceProfesores([](Profesor* a, Profesor* b) { return a->getCedula() < b->getCedula(); }),
      tablaProfesores(101, [](Profesor* p) { return p->getCedula(); }),
      tablaMaterias(101, [](Materia* m) { return m->getNrc(); }),
      tablaRegistros(101, [](Registro* r) { return std::to_string(r->getId()); }),
      tablaFranjas(17, [](Franja* f) { return std::to_string(f->getId()); }) {
    bool habiaFranjas = Archivo::existenFranjas();
    Archivo::cargarFranjas(franjas);
    franjas.mostrar([&](Franja* f) {
        if (f->getId() > contadorFranjas) {
            contadorFranjas = f->getId();
        }
    });
    if (Archivo::mayorIdFranjaIgnorada() > contadorFranjas) {
        contadorFranjas = Archivo::mayorIdFranjaIgnorada();
    }
    if (!habiaFranjas) {
        crearFranjasIniciales();
    }

    Archivo::cargarProfesores(profesores);
    Archivo::cargarMaterias(materias, franjas);
    Archivo::cargarAsignaciones(profesores, materias);
    Archivo::cargarRegistros(registros, profesores);
    contadorRegistros = Archivo::mayorIdRegistroIgnorado();
    registros.mostrar([&](Registro* r) {
        if (r->getId() > contadorRegistros) {
            contadorRegistros = r->getId();
        }
    });

    // El correo no se guarda: se genera de nuevo en el orden de carga.
    profesores.mostrar([&](Profesor* p) { p->setCorreo(generarCorreo(p)); });

    // Al arrancar no se escribe nada; los archivos cambian solo cuando hay cambios.
    reconstruirIndices();
    std::cout << "Datos cargados: " << profesores.cantidad() << " docente(s), "
              << materias.cantidad() << " materia(s), " << franjas.cantidad() << " franja(s), "
              << registros.cantidad() << " registro(s).\n";
}

Sistema::~Sistema() {
    registros.mostrar([](Registro* r) { delete r; });
    profesores.mostrar([](Profesor* p) { delete p; });
    materias.mostrar([](Materia* m) { delete m; });
    franjas.mostrar([](Franja* f) { delete f; });
}

int Sistema::leerEntero(const std::string& mensaje, int minimo, int maximo) {
    return Teclado::ingresarEntero(mensaje, minimo, maximo);
}

std::string Sistema::leerHora(const std::string& mensaje) {
    std::cout << mensaje << "\n";
    int hora = leerEntero("Hora (0-23): ", 0, 23);
    int minuto = leerEntero("Minutos (0-59): ", 0, 59);
    return minutosAHora(hora * 60 + minuto);
}

int Sistema::minutosActuales() {
    if (minutosSimulados >= 0) {
        return minutosSimulados;
    }
    std::time_t t = std::time(nullptr);
    std::tm* x = std::localtime(&t);
    return x->tm_hour * 60 + x->tm_min;
}

Tiempo* Sistema::ahora() {
    std::time_t t = std::time(nullptr);
    std::tm* x = std::localtime(&t);
    int hora = x->tm_hour;
    int minuto = x->tm_min;
    int segundo = x->tm_sec;
    if (minutosSimulados >= 0) {
        hora = minutosSimulados / 60;
        minuto = minutosSimulados % 60;
        segundo = 0;
    }
    Fecha fecha = fechaEstaSimulada
                      ? fechaSimulada
                      : Fecha(x->tm_mday, x->tm_mon + 1, x->tm_year + 1900);
    return new Tiempo(hora, minuto, segundo, fecha);
}

std::string Sistema::minutosAHora(int minutos) const {
    return Franja::horaTexto(minutos);
}

Franja* Sistema::buscarFranja(int id) const {
    Nodo<Franja*>* n = tablaFranjas.buscar(std::to_string(id));
    return n ? n->getDato() : nullptr;
}

Profesor* Sistema::buscarProfesor(const std::string& cedula) const {
    Nodo<Profesor*>* n = tablaProfesores.buscar(cedula);
    return n ? n->getDato() : nullptr;
}

Materia* Sistema::buscarMateria(const std::string& nrc) const {
    Nodo<Materia*>* n = tablaMaterias.buscar(nrc);
    return n ? n->getDato() : nullptr;
}

Registro* Sistema::buscarRegistro(int id) const {
    Nodo<Registro*>* n = tablaRegistros.buscar(std::to_string(id));
    return n ? n->getDato() : nullptr;
}

std::string Sistema::generarCorreo(Profesor* p) const {
    std::string nombres = p->getNombre();
    std::string apellidos = p->getApellido();
    std::size_t espacio = nombres.find(' ');
    // Si solo hay un nombre, no existe segunda inicial (antes se repetia: "jjperez").
    std::string segundo = espacio == std::string::npos ? "" : nombres.substr(espacio + 1);
    std::string base = normalizarCorreo(primeraLetra(nombres) + primeraLetra(segundo)
                                        + apellidos.substr(0, apellidos.find(' ')));
    std::string correo = base + "@espe.edu.ec";
    int sufijo = 1;
    while (profesores.buscar([&](Profesor* q) {
               return q != p && q->getCorreo() == correo;
           }) != nullptr) {
        correo = base + std::to_string(sufijo++) + "@espe.edu.ec";
    }
    return Validaciones::correoValido(correo) ? correo : "";
}

bool Sistema::tieneRegistrosNrc(const std::string& nrc) const {
    return registros.buscar([&](Registro* r) { return r->getNrc() == nrc; }) != nullptr;
}

bool Sistema::tieneRegistrosFranja(const Franja* f) const {
    bool hallado = false;
    materias.mostrar([&](Materia* m) {
        if (m->getFranja() == f && tieneRegistrosNrc(m->getNrc())) {
            hallado = true;
        }
    });
    return hallado;
}

bool Sistema::franjaEnUso(const Franja* f) const {
    return materias.buscar([&](Materia* m) { return m->getFranja() == f; }) != nullptr;
}

Materia* Sistema::materiaEnVentana(Profesor* p, bool entrada) {
    int actual = minutosActuales();
    Materia* encontrada = nullptr;
    p->getMaterias()->mostrar([&](Materia* m) {
        Franja* f = m->getFranja();
        int referencia = entrada ? f->getHoraInicio() : f->getHoraFin();
        if (actual >= referencia - TOLERANCIA && actual <= referencia + TOLERANCIA) {
            encontrada = m;
        }
    });
    return encontrada;
}

Registro* Sistema::registroPendiente(const std::string& cedula) const {
    Nodo<Registro*>* n = registros.buscar([&](Registro* r) {
        return r->getCedula() == cedula && r->getHoraSalida() == nullptr;
    });
    return n ? n->getDato() : nullptr;
}

void Sistema::reconstruirIndices() {
    tablaProfesores.generar(profesores);
    tablaMaterias.generar(materias);
    tablaRegistros.generar(registros);
    tablaFranjas.generar(franjas);
    indiceProfesores.generar(profesores);
}

void Sistema::guardarTodo() {
    reconstruirIndices();
    Archivo::guardarFranjas(franjas);
    Archivo::guardarProfesores(profesores);
    Archivo::guardarMaterias(materias);
    Archivo::guardarAsignaciones(profesores);
    Archivo::guardarRegistros(registros);
}

void Sistema::crearFranjasIniciales() {
    for (int i = 0; i < Franja::TOTAL_BLOQUES; ++i) {
        int inicio = Franja::PRIMER_INICIO + i * Franja::DURACION;
        franjas.insertar(new Franja(++contadorFranjas, "Franja " + std::to_string(i + 1),
                                    inicio, inicio + Franja::DURACION));
    }
    Archivo::guardarFranjas(franjas);
}

void Sistema::imprimirRegistro(const Registro* r) const {
    Materia* m = buscarMateria(r->getNrc());
    std::cout << "ID: " << r->getId() << " | Docente: " << r->getNombreProfesor() << " "
              << r->getApellidoProfesor() << " | Cedula: " << r->getCedula()
              << " | NRC: " << r->getNrc();
    if (m) {
        std::cout << " (" << m->getNombre() << ")";
    }
    std::cout << " | Entrada: " << r->getHoraEntrada()->toString() << " | Salida: "
              << (r->getHoraSalida() ? r->getHoraSalida()->toString() : "PENDIENTE") << "\n";
}

void Sistema::mostrarHistorialProfesor(const std::string& cedula) const {
    int total = 0;
    registros.mostrar([&](Registro* r) {
        if (r->getCedula() == cedula) {
            imprimirRegistro(r);
            ++total;
        }
    });
    if (total == 0) {
        std::cout << "Esa cedula no tiene registros.\n";
    }
}

void Sistema::mostrarRegistrosOrdenados() const {
    int n = registros.cantidad();
    if (n == 0) {
        std::cout << "No hay registros.\n";
        return;
    }
    Registro** a = Ordenamiento<Registro*>::aArreglo(registros);
    for (int x = 0; x < n - 1; ++x) {
        for (int y = x + 1; y < n; ++y) {
            Tiempo* tx = (*(a + x))->getHoraEntrada();
            Tiempo* ty = (*(a + y))->getHoraEntrada();
            bool anterior = tx->getFecha() < ty->getFecha()
                            || (tx->getFecha() == ty->getFecha()
                                && tx->aMinutos() < ty->aMinutos());
            if (anterior) {
                Registro* temporal = *(a + x);
                *(a + x) = *(a + y);
                *(a + y) = temporal;
            }
        }
    }
    for (int x = 0; x < n; ++x) {
        imprimirRegistro(*(a + x));
    }
    delete[] a;
}

// Pide una cédula válida y devuelve el docente, o nullptr con el mensaje de error.
Profesor* Sistema::pedirDocente() const {
    std::string cedula = Teclado::ingresarNumeros("Cedula: ", 10);
    if (!Validaciones::cedulaValida(cedula)) {
        std::cout << "Cedula invalida.\n";
        return nullptr;
    }
    Profesor* p = buscarProfesor(cedula);
    if (!p) {
        std::cout << "Docente no encontrado.\n";
    }
    return p;
}

void Sistema::agregarProfesor() {
    std::string cedula = Teclado::ingresarNumeros("Cedula: ", 10);
    if (!Validaciones::cedulaValida(cedula)) {
        std::cout << "Cedula invalida.\n";
        return;
    }
    if (buscarProfesor(cedula)) {
        std::cout << "Ya existe un docente con esa cedula.\n";
        return;
    }
    Profesor* p = new Profesor();
    p->setCedula(cedula);
    p->setNombre(Teclado::ingresarLetras("Nombre(s): ", 30));
    p->setApellido(Teclado::ingresarLetras("Apellido(s): ", 30));
    p->setCorreo(generarCorreo(p));
    profesores.insertar(p);
    guardarTodo();
    std::cout << "Docente registrado. Correo: " << p->getCorreo() << "\n";
}

void Sistema::eliminarProfesor() {
    if (profesores.estaVacia()) {
        std::cout << "No hay docentes.\n";
        return;
    }
    Profesor* p = pedirDocente();
    if (!p) {
        return;
    }
    std::cout << "Docente: " << nombreCompleto(p) << "\nMaterias que se liberaran: "
              << p->getMaterias()->cantidad() << "\nEl historial de asistencia se conservara.\n";
    Registro* pendiente = registroPendiente(p->getCedula());
    if (pendiente) {
        std::cout << "ADVERTENCIA: tiene una salida pendiente del NRC " << pendiente->getNrc()
                  << ".\n";
    }
    if (!Teclado::confirmar("Desea eliminar al docente")) {
        return;
    }
    p->getMaterias()->mostrar([](Materia* m) { m->setOcupado(false); });
    p->liberarMaterias();
    tablaProfesores.eliminar(p->getCedula());
    indiceProfesores.vaciar();
    profesores.eliminar([&](Profesor* x) { return x == p; });
    delete p;
    guardarTodo();
    std::cout << "Docente eliminado y materias liberadas.\n";
}

void Sistema::buscarProfesorMenu() const {
    if (profesores.estaVacia()) {
        std::cout << "No hay docentes.\n";
        return;
    }
    std::string cedula = Teclado::ingresarNumeros("Cedula: ", 10);
    if (!Validaciones::cedulaValida(cedula)) {
        std::cout << "Cedula invalida.\n";
        return;
    }
    Nodo<Profesor*>* nodo = tablaProfesores.buscarConTraza(cedula);
    if (nodo) {
        imprimirDocente(nodo->getDato());
    } else {
        std::cout << "Docente no encontrado.\n";
    }
}

void Sistema::mostrarProfesores() const {
    if (profesores.estaVacia()) {
        std::cout << "No hay docentes.\n";
        return;
    }
    profesores.mostrar(imprimirDocente);
}

void Sistema::ordenarProfesores() const {
    int n = profesores.cantidad();
    if (n == 0) {
        std::cout << "No hay docentes.\n";
        return;
    }
    Profesor** a = Ordenamiento<Profesor*>::aArreglo(profesores);
    Ordenamiento<Profesor*>::conteoPorDigitos(a, n, [](Profesor* p) { return p->getCedula(); });
    Ordenamiento<Profesor*>::mostrar(a, n, [](Profesor* p) {
        std::cout << p->getCedula() << " | " << nombreCompleto(p) << "\n";
    });
    delete[] a;
}

void Sistema::asignarMateria() {
    if (profesores.estaVacia()) {
        std::cout << "No hay docentes.\n";
        return;
    }
    if (materias.estaVacia()) {
        std::cout << "No hay materias.\n";
        return;
    }
    Profesor* p = pedirDocente();
    if (!p) {
        return;
    }
    ListaDoble<Materia*> disponibles;
    materias.mostrar([&](Materia* m) {
        if (!m->getOcupado() && !p->tieneChoque(m->getFranja())) {
            disponibles.insertar(m);
        }
    });
    if (disponibles.estaVacia()) {
        std::cout << "No hay materias disponibles para este docente.\n";
        return;
    }
    std::cout << "Materias disponibles:\n";
    disponibles.mostrar(imprimirMateria);
    std::string nrc = Teclado::ingresarNumeros("NRC a asignar: ", 5);
    Nodo<Materia*>* n = disponibles.buscar([&](Materia* m) { return m->getNrc() == nrc; });
    if (!n) {
        std::cout << "El NRC no pertenece a la lista mostrada.\n";
        return;
    }
    p->asignarMateria(n->getDato());
    n->getDato()->setOcupado(true);
    guardarTodo();
    std::cout << "Materia asignada.\n";
}

void Sistema::buscarProfesorArbolMenu() const {
    if (profesores.estaVacia()) {
        std::cout << "No hay docentes.\n";
        return;
    }
    std::string cedula = Teclado::ingresarNumeros("Cedula: ", 10);
    VisorArbol visor;
    visor.mostrarBusqueda<Profesor*>(
        indiceProfesores,
        [&](Profesor* p) { return cedula.compare(p->getCedula()); },
        [](Profesor* p) { return p->getCedula(); },
        [](Profesor* p) { std::cout << p->getCedula() << " | " << nombreCompleto(p); });
}

void Sistema::mostrarArbolProfesores() const {
    if (profesores.estaVacia()) {
        std::cout << "No hay docentes.\n";
        return;
    }
    VisorArbol visor;
    visor.mostrarArbol<Profesor*>(
        indiceProfesores,
        [](Profesor* p) { return p->getCedula(); },
        [](Profesor* p) { std::cout << p->getCedula() << " | " << nombreCompleto(p); });
}

void Sistema::mostrarTablaHash() const {
    if (profesores.estaVacia()) {
        std::cout << "No hay docentes.\n";
        return;
    }
    tablaProfesores.mostrarTabla();
}

void Sistema::gestionDocentes() {
    int opcion;
    do {
        std::cout << "\n--- GESTION DE DOCENTES ---\n"
                  << "1. Registrar\n"
                  << "2. Eliminar\n"
                  << "3. Buscar por cedula (hash)\n"
                  << "4. Mostrar\n"
                  << "5. Ordenar por cedula\n"
                  << "6. Asignar materia\n"
                  << "7. Buscar por arbol rojo-negro\n"
                  << "8. Mostrar arbol\n"
                  << "9. Ver distribucion de la tabla hash\n"
                  << "0. Volver\n";
        opcion = leerEntero("Opcion: ", 0, 9);
        switch (opcion) {
            case 1: agregarProfesor(); break;
            case 2: eliminarProfesor(); break;
            case 3: buscarProfesorMenu(); break;
            case 4: mostrarProfesores(); break;
            case 5: ordenarProfesores(); break;
            case 6: asignarMateria(); break;
            case 7: buscarProfesorArbolMenu(); break;
            case 8: mostrarArbolProfesores(); break;
            case 9: mostrarTablaHash(); break;
            default: break;
        }
    } while (opcion != 0);
}

// Pide el ID de una franja mostrando antes las disponibles.
Franja* Sistema::pedirFranja() {
    if (franjas.estaVacia()) {
        std::cout << "No hay franjas.\n";
        return nullptr;
    }
    mostrarFranjas();
    int id = Teclado::ingresarEntero("ID de franja: ", 6);
    Franja* f = buscarFranja(id);
    if (!f) {
        std::cout << "Franja no encontrada.\n";
    }
    return f;
}

void Sistema::agregarMateria() {
    if (franjas.estaVacia()) {
        std::cout << "Primero debe crear una franja\n";
        return;
    }
    std::string nrc = Teclado::ingresarNumeros("NRC (5 digitos): ", 5);
    if (!Validaciones::nrcValido(nrc)) {
        std::cout << "NRC invalido.\n";
        return;
    }
    if (buscarMateria(nrc)) {
        std::cout << "Ya existe una materia con ese NRC.\n";
        return;
    }
    std::string nombre = Teclado::ingresarLetras("Nombre de la materia: ", 40);
    Franja* f = pedirFranja();
    if (!f) {
        return;
    }
    Materia* m = new Materia();
    m->setNrc(nrc);
    m->setNombre(nombre);
    m->setFranja(f);
    materias.insertar(m);
    guardarTodo();
    std::cout << "Materia registrada.\n";
}

void Sistema::eliminarMateria() {
    if (materias.estaVacia()) {
        std::cout << "No hay materias.\n";
        return;
    }
    Materia* m = buscarMateria(Teclado::ingresarNumeros("NRC: ", 5));
    if (!m) {
        std::cout << "Materia no encontrada.\n";
        return;
    }
    if (m->getOcupado()) {
        std::cout << "No se puede eliminar una materia asignada.\n";
        return;
    }
    if (tieneRegistrosNrc(m->getNrc())) {
        std::cout << "No se puede eliminar porque existen registros historicos.\n";
        return;
    }
    if (!Teclado::confirmar("Desea eliminar la materia")) {
        return;
    }
    tablaMaterias.eliminar(m->getNrc());
    materias.eliminar([&](Materia* x) { return x == m; });
    delete m;
    guardarTodo();
    std::cout << "Materia eliminada.\n";
}

void Sistema::buscarMateriaMenu() const {
    if (materias.estaVacia()) {
        std::cout << "No hay materias.\n";
        return;
    }
    Materia* m = buscarMateria(Teclado::ingresarNumeros("NRC: ", 5));
    if (m) {
        imprimirMateria(m);
    } else {
        std::cout << "Materia no encontrada.\n";
    }
}

void Sistema::mostrarMaterias() const {
    if (materias.estaVacia()) {
        std::cout << "No hay materias.\n";
        return;
    }
    materias.mostrar(imprimirMateria);
}

void Sistema::ordenarMaterias() const {
    int n = materias.cantidad();
    if (n == 0) {
        std::cout << "No hay materias.\n";
        return;
    }
    Materia** a = Ordenamiento<Materia*>::aArreglo(materias);
    Ordenamiento<Materia*>::conteoDirecto(a, n, 99999, [](Materia* m) {
        return aNumero(m->getNrc());
    });
    Ordenamiento<Materia*>::mostrar(a, n, imprimirMateria);
    delete[] a;
}

void Sistema::cambiarNombreMateria() {
    if (materias.estaVacia()) {
        std::cout << "No hay materias.\n";
        return;
    }
    Materia* m = buscarMateria(Teclado::ingresarNumeros("NRC: ", 5));
    if (!m) {
        std::cout << "Materia no encontrada.\n";
        return;
    }
    if (tieneRegistrosNrc(m->getNrc())) {
        std::cout << "No se puede modificar: existen registros historicos.\n";
        return;
    }
    m->setNombre(Teclado::ingresarLetras("Nuevo nombre: ", 40));
    guardarTodo();
    std::cout << "Nombre actualizado.\n";
}

void Sistema::gestionMateria() {
    int opcion;
    do {
        std::cout << "\n--- GESTION DE MATERIAS ---\n"
                  << "1. Registrar\n"
                  << "2. Eliminar\n"
                  << "3. Buscar por NRC\n"
                  << "4. Mostrar\n"
                  << "5. Ordenar por NRC\n"
                  << "6. Cambiar nombre\n"
                  << "0. Volver\n";
        opcion = leerEntero("Opcion: ", 0, 6);
        switch (opcion) {
            case 1: agregarMateria(); break;
            case 2: eliminarMateria(); break;
            case 3: buscarMateriaMenu(); break;
            case 4: mostrarMaterias(); break;
            case 5: ordenarMaterias(); break;
            case 6: cambiarNombreMateria(); break;
            default: break;
        }
    } while (opcion != 0);
}

void Sistema::mostrarFranjas() const {
    if (franjas.estaVacia()) {
        std::cout << "No hay franjas.\n";
        return;
    }
    franjas.mostrar([](Franja* f) {
        std::cout << "ID " << f->getId() << " | " << f->toString() << "\n";
    });
}

// Solo permite recuperar uno de los siete bloques fijos que falte.
void Sistema::agregarFranja() {
    if (franjas.cantidad() >= Franja::TOTAL_BLOQUES) {
        std::cout << "Ya existen las siete franjas permitidas.\n";
        return;
    }
    auto ocupado = [&](int inicio) {
        return franjas.buscar([&](Franja* f) { return f->getHoraInicio() == inicio; }) != nullptr;
    };
    std::cout << "Bloques disponibles:\n";
    for (int i = 0; i < Franja::TOTAL_BLOQUES; ++i) {
        int inicio = Franja::PRIMER_INICIO + i * Franja::DURACION;
        if (!ocupado(inicio)) {
            std::cout << i + 1 << ". " << minutosAHora(inicio) << " - "
                      << minutosAHora(inicio + Franja::DURACION) << "\n";
        }
    }
    int bloque = leerEntero("Bloque: ", 1, Franja::TOTAL_BLOQUES);
    int inicio = Franja::PRIMER_INICIO + (bloque - 1) * Franja::DURACION;
    if (ocupado(inicio)) {
        std::cout << "Ese horario ya existe.\n";
        return;
    }
    std::string nombre = "Franja " + std::to_string(bloque);
    if (franjas.buscar([&](Franja* f) { return f->getNombre() == nombre; })) {
        std::cout << "Ya existe una franja con ese nombre.\n";
        return;
    }
    franjas.insertar(new Franja(++contadorFranjas, nombre, inicio, inicio + Franja::DURACION));
    guardarTodo();
    std::cout << "Franja agregada.\n";
}

// Las horas nunca cambian: solo se renombra una franja sin materias.
void Sistema::modificarFranja() {
    Franja* f = pedirFranja();
    if (!f) {
        return;
    }
    if (franjaEnUso(f)) {
        std::cout << "No se puede modificar una franja con materias asignadas.\n";
        return;
    }
    std::string nombre = Teclado::ingresarLetras("Nuevo nombre: ", 30);
    if (franjas.buscar([&](Franja* x) { return x != f && x->getNombre() == nombre; })) {
        std::cout << "Ya existe una franja con ese nombre.\n";
        return;
    }
    f->setNombre(nombre);
    guardarTodo();
    std::cout << "Franja actualizada.\n";
}

void Sistema::eliminarFranja() {
    Franja* f = pedirFranja();
    if (!f) {
        return;
    }
    if (franjaEnUso(f)) {
        std::cout << "No se puede eliminar una franja con materias asignadas.\n";
        return;
    }
    if (!Teclado::confirmar("Desea eliminar esta franja")) {
        return;
    }
    tablaFranjas.eliminar(std::to_string(f->getId()));
    franjas.eliminar([&](Franja* x) { return x == f; });
    delete f;
    guardarTodo();
    std::cout << "Franja eliminada.\n";
}

void Sistema::buscarFranjaMenu() {
    if (franjas.estaVacia()) {
        std::cout << "No hay franjas.\n";
        return;
    }
    Franja* f = buscarFranja(Teclado::ingresarEntero("ID de franja: ", 6));
    std::cout << (f ? f->toString() : "Franja no encontrada.") << "\n";
}

void Sistema::ordenarFranjas() const {
    int n = franjas.cantidad();
    if (n == 0) {
        std::cout << "No hay franjas.\n";
        return;
    }
    Franja** a = Ordenamiento<Franja*>::aArreglo(franjas);
    Ordenamiento<Franja*>::conteoDirecto(a, n, 1439, [](Franja* f) { return f->getHoraInicio(); });
    Ordenamiento<Franja*>::mostrar(a, n, [](Franja* f) { std::cout << f->toString() << "\n"; });
    delete[] a;
}

void Sistema::gestionFranja() {
    int opcion;
    do {
        std::cout << "\n--- GESTION DE FRANJAS ---\n"
                  << "1. Agregar\n"
                  << "2. Modificar\n"
                  << "3. Eliminar\n"
                  << "4. Buscar\n"
                  << "5. Mostrar\n"
                  << "6. Ordenar por hora de inicio\n"
                  << "0. Volver\n";
        opcion = leerEntero("Opcion: ", 0, 6);
        switch (opcion) {
            case 1: agregarFranja(); break;
            case 2: modificarFranja(); break;
            case 3: eliminarFranja(); break;
            case 4: buscarFranjaMenu(); break;
            case 5: mostrarFranjas(); break;
            case 6: ordenarFranjas(); break;
            default: break;
        }
    } while (opcion != 0);
}

bool Sistema::fechaPermiteAsistencia(const Fecha& hoy) const {
    if (hoy < INICIO_PERIODO || FIN_PERIODO < hoy) {
        std::cout << "Fecha fuera del periodo academico.\n";
        return false;
    }
    if (hoy.diaSemana() == 0 || hoy.diaSemana() == 6) {
        std::cout << "No se registra asistencia sabados ni domingos.\n";
        return false;
    }
    if (FeriadosEcuador::esFeriado(hoy)) {
        std::cout << "Es feriado nacional. No se registra asistencia.\n";
        return false;
    }
    return true;
}

void Sistema::registrarEntrada() {
    if (profesores.estaVacia()) {
        std::cout << "No hay docentes.\n";
        return;
    }
    Tiempo* t = ahora();
    if (!fechaPermiteAsistencia(t->getFecha())) {
        delete t;
        return;
    }
    Profesor* p = pedirDocente();
    if (!p) {
        delete t;
        return;
    }
    if (p->getMaterias()->estaVacia()) {
        std::cout << "El docente no tiene materias asignadas.\n";
        delete t;
        return;
    }
    Materia* m = materiaEnVentana(p, true);
    bool repetida = m && registros.buscar([&](Registro* r) {
        return r->getCedula() == p->getCedula() && r->getNrc() == m->getNrc()
               && r->getHoraEntrada()->getFecha() == t->getFecha();
    }) != nullptr;
    Registro* pendiente = registroPendiente(p->getCedula());
    if (repetida) {
        std::cout << "La entrada de esta materia ya esta registrada.\n";
    } else if (pendiente) {
        std::cout << "No puede registrar entrada: falta la salida de la materia NRC "
                  << pendiente->getNrc() << ".\n";
    } else if (!m) {
        std::cout << "Fuera del horario de entrada.\n";
    } else if (contadorRegistros >= 999999) {
        std::cout << "No quedan IDs disponibles.\n";
    } else {
        Registro* r = new Registro();
        r->setId(++contadorRegistros);
        r->setCedula(p->getCedula());
        r->setNombreProfesor(p->getNombre());
        r->setApellidoProfesor(p->getApellido());
        r->setNrc(m->getNrc());
        r->setHoraEntrada(t);
        registros.insertar(r);
        guardarTodo();
        std::cout << "Entrada registrada para " << m->getNombre() << " a las "
                  << minutosAHora(t->aMinutos()) << ".\n";
        return;
    }
    delete t;
}

void Sistema::registrarSalida() {
    if (profesores.estaVacia()) {
        std::cout << "No hay docentes.\n";
        return;
    }
    Tiempo* t = ahora();
    if (!fechaPermiteAsistencia(t->getFecha())) {
        delete t;
        return;
    }
    Profesor* p = pedirDocente();
    if (!p) {
        delete t;
        return;
    }
    Materia* m = materiaEnVentana(p, false);
    if (!m) {
        std::cout << "Fuera del horario de salida.\n";
        delete t;
        return;
    }
    Nodo<Registro*>* n = registros.buscar([&](Registro* r) {
        return r->getCedula() == p->getCedula() && r->getNrc() == m->getNrc()
               && r->getHoraEntrada()->getFecha() == t->getFecha();
    });
    if (!n) {
        std::cout << "No tiene entrada registrada para esta materia.\n";
        delete t;
    } else if (n->getDato()->getHoraSalida()) {
        std::cout << "La salida de esta materia ya esta registrada.\n";
        delete t;
    } else {
        n->getDato()->setHoraSalida(t);
        guardarTodo();
        std::cout << "Salida registrada a las " << minutosAHora(t->aMinutos()) << ".\n";
    }
}

// Para salidas olvidadas: se guarda la hora final de la franja del día de la entrada.
void Sistema::cerrarSalidaPendiente() {
    if (registros.estaVacia()) {
        std::cout << "No hay registros.\n";
        return;
    }
    std::string cedula = Teclado::ingresarNumeros("Cedula: ", 10);
    Registro* r = registroPendiente(cedula);
    if (!r) {
        std::cout << "Esa cedula no tiene salidas pendientes.\n";
        return;
    }
    imprimirRegistro(r);
    Tiempo* entrada = r->getHoraEntrada();
    Materia* m = buscarMateria(r->getNrc());
    int fin;
    if (m) {
        fin = m->getFranja()->getHoraFin();
    } else {
        int bloque = (entrada->aMinutos() + TOLERANCIA - Franja::PRIMER_INICIO) / Franja::DURACION;
        fin = Franja::PRIMER_INICIO + (bloque + 1) * Franja::DURACION;
    }
    Tiempo* actual = ahora();
    bool vencida = entrada->getFecha() < actual->getFecha()
                   || (entrada->getFecha() == actual->getFecha()
                       && actual->aMinutos() > fin + TOLERANCIA);
    delete actual;
    if (!vencida) {
        std::cout << "La clase aun no vence: use Registrar salida.\n";
        return;
    }
    if (!Teclado::confirmar("Cerrar con la salida a las " + minutosAHora(fin))) {
        return;
    }
    r->setHoraSalida(new Tiempo(fin / 60, fin % 60, 0, entrada->getFecha()));
    guardarTodo();
    std::cout << "Salida pendiente cerrada.\n";
}

void Sistema::buscarRegistroMenu() {
    if (registros.estaVacia()) {
        std::cout << "No hay registros.\n";
        return;
    }
    std::cout << "Buscar por: 1. ID  2. Cedula  3. NRC\n";
    int opcion = leerEntero("Opcion: ", 1, 3);
    if (opcion == 1) {
        Registro* r = buscarRegistro(Teclado::ingresarEntero("ID: ", 6));
        if (r) {
            imprimirRegistro(r);
        } else {
            std::cout << "Registro no encontrado.\n";
        }
    } else if (opcion == 2) {
        mostrarHistorialProfesor(Teclado::ingresarNumeros("Cedula: ", 10));
    } else {
        std::string nrc = Teclado::ingresarNumeros("NRC: ", 5);
        int total = 0;
        registros.mostrar([&](Registro* r) {
            if (r->getNrc() == nrc) {
                imprimirRegistro(r);
                ++total;
            }
        });
        if (total == 0) {
            std::cout << "No hay registros para ese NRC.\n";
        }
    }
}

// Pide día, mes y año con el teclado numérico; devuelve false si la fecha no existe.
static bool pedirFecha(const std::string& titulo, Fecha& fecha) {
    std::cout << titulo << "\n";
    int dia = Teclado::ingresarEntero("Dia: ", 1, 31);
    int mes = Teclado::ingresarEntero("Mes: ", 1, 12);
    int anio = Teclado::ingresarEntero("Año: ", 1970, 2100);
    Fecha leida(dia, mes, anio);
    if (!leida.esValida()) {
        std::cout << "La fecha no existe en el calendario.\n";
        return false;
    }
    fecha = leida;
    return true;
}

void Sistema::filtrarRegistrosFechas() const {
    if (registros.estaVacia()) {
        std::cout << "No hay registros.\n";
        return;
    }
    Fecha desde, hasta;
    if (!pedirFecha("Fecha inicial", desde) || !pedirFecha("Fecha final", hasta)) {
        return;
    }
    if (hasta < desde) {
        std::cout << "Rango de fechas invalido.\n";
        return;
    }
    std::string cedula;
    if (Teclado::confirmar("Filtrar tambien por cedula")) {
        cedula = Teclado::ingresarNumeros("Cedula: ", 10);
    }
    int total = 0;
    registros.mostrar([&](Registro* r) {
        Fecha f = r->getHoraEntrada()->getFecha();
        if (!(f < desde) && !(hasta < f) && (cedula.empty() || r->getCedula() == cedula)) {
            imprimirRegistro(r);
            ++total;
        }
    });
    if (total == 0) {
        std::cout << "No existen registros en ese rango.\n";
    }
}

void Sistema::ordenarRegistrosPorId() const {
    int n = registros.cantidad();
    if (n == 0) {
        std::cout << "No hay registros.\n";
        return;
    }
    Registro** a = Ordenamiento<Registro*>::aArreglo(registros);
    int maximo = 0;
    for (int i = 0; i < n; ++i) {
        int id = (*(a + i))->getId();
        if (id > maximo) {
            maximo = id;
        }
    }
    Ordenamiento<Registro*>::conteoDirecto(a, n, maximo, [](Registro* r) {
        return r->getId();
    });
    Ordenamiento<Registro*>::mostrar(a, n, [&](Registro* r) { imprimirRegistro(r); });
    delete[] a;
}

void Sistema::eliminarRegistro() {
    if (registros.estaVacia()) {
        std::cout << "No hay registros.\n";
        return;
    }
    std::string cedula = Teclado::ingresarNumeros("Cedula: ", 10);
    if (!registros.buscar([&](Registro* r) { return r->getCedula() == cedula; })) {
        std::cout << "Esa cedula no tiene registros.\n";
        return;
    }
    mostrarHistorialProfesor(cedula);
    Registro* r = buscarRegistro(Teclado::ingresarEntero("ID del registro: ", 6));
    if (!r || r->getCedula() != cedula) {
        std::cout << "ID no valido para esa cedula.\n";
        return;
    }
    if (!Teclado::confirmar("Esta seguro de eliminar este registro")) {
        return;
    }
    tablaRegistros.eliminar(std::to_string(r->getId()));
    registros.eliminar([&](Registro* x) { return x == r; });
    delete r;
    guardarTodo();
    std::cout << "Registro eliminado.\n";
}

void Sistema::gestionRegistro() {
    int opcion;
    do {
        std::cout << "\n--- GESTION DE REGISTROS ---\n"
                  << "1. Registrar entrada\n"
                  << "2. Registrar salida\n"
                  << "3. Buscar registros\n"
                  << "4. Mostrar todos (recientes primero)\n"
                  << "5. Filtrar por fechas\n"
                  << "6. Eliminar registro\n"
                  << "7. Ordenar por ID\n"
                  << "8. Cerrar salida pendiente\n"
                  << "0. Volver\n";
        opcion = leerEntero("Opcion: ", 0, 8);
        switch (opcion) {
            case 1: registrarEntrada(); break;
            case 2: registrarSalida(); break;
            case 3: buscarRegistroMenu(); break;
            case 4: mostrarRegistrosOrdenados(); break;
            case 5: filtrarRegistrosFechas(); break;
            case 6: eliminarRegistro(); break;
            case 7: ordenarRegistrosPorId(); break;
            case 8: cerrarSalidaPendiente(); break;
            default: break;
        }
    } while (opcion != 0);
}

void Sistema::simularHora() {
    std::cout << "1. Simular fecha y hora\n2. Volver a la fecha y hora reales\n0. Cancelar\n";
    int opcion = leerEntero("Opcion: ", 0, 2);
    if (opcion == 2) {
        minutosSimulados = -1;
        fechaEstaSimulada = false;
        std::cout << "Se utiliza fecha y hora reales.\n";
    }
    if (opcion != 1) {
        return;
    }
    Fecha fecha;
    if (!pedirFecha("Fecha simulada", fecha)) {
        return;
    }
    if (fecha < INICIO_PERIODO || FIN_PERIODO < fecha) {
        std::cout << "La fecha debe estar entre 21/09/2026 y 12/02/2027.\n";
        return;
    }
    std::string hora = leerHora("Hora simulada");
    fechaSimulada = fecha;
    fechaEstaSimulada = true;
    minutosSimulados = std::stoi(hora.substr(0, 2)) * 60 + std::stoi(hora.substr(3, 2));
    std::cout << "Fecha y hora simuladas: " << fecha.toString() << " " << hora << "\n";
}

void Sistema::mostrarFeriadosAnio() {
    int anio = leerEntero("Año: ", 1970, 2100);
    ListaDoble<FeriadoInfo> lista;
    FeriadosEcuador::obtener(anio, lista);
    std::cout << "FERIADOS NACIONALES " << anio << "\n";
    lista.mostrar([](FeriadoInfo f) {
        std::cout << f.fecha.toString() << " | " << f.nombre;
        if (f.trasladado()) {
            std::cout << " (trasladado desde " << f.original.toString() << ")";
        }
        std::cout << "\n";
    });
}

static std::string nombreMes(int mes) {
    switch (mes) {
        case 1: return "ENERO";
        case 2: return "FEBRERO";
        case 3: return "MARZO";
        case 4: return "ABRIL";
        case 5: return "MAYO";
        case 6: return "JUNIO";
        case 7: return "JULIO";
        case 8: return "AGOSTO";
        case 9: return "SEPTIEMBRE";
        case 10: return "OCTUBRE";
        case 11: return "NOVIEMBRE";
        default: return "DICIEMBRE";
    }
}

void Sistema::mostrarCalendarioMes() {
    int anio = leerEntero("Año: ", 1970, 2100);
    int mes = leerEntero("Mes (1-12): ", 1, 12);
    ListaDoble<FeriadoInfo> lista;
    FeriadosEcuador::obtener(anio, lista);

    std::cout << "\n" << nombreMes(mes) << " - AÑO " << anio << "\n";
    std::cout << "DOM LUN MAR MIE JUE VIE SAB\n";
    int inicio = Fecha(1, mes, anio).diaSemana();
    for (int i = 0; i < inicio; ++i) {
        std::cout << "    ";
    }
    for (int d = 1; Fecha(d, mes, anio).esValida(); ++d) {
        Fecha fecha(d, mes, anio);
        bool feriado = lista.buscar([&](FeriadoInfo x) { return x.fecha == fecha; }) != nullptr;
        std::cout << (feriado ? "[" : " ") << (d < 10 ? " " : "") << d << (feriado ? "]" : " ");
        if ((inicio + d) % 7 == 0) {
            std::cout << "\n";
        }
    }
    std::cout << "\n\nFeriados del mes (entre corchetes):\n";
    lista.mostrar([&](FeriadoInfo x) {
        if (x.fecha.getMes() == mes) {
            std::cout << x.fecha.toString() << " | " << x.nombre << "\n";
        }
    });
}

void Sistema::menu() {
    int opcion;
    do {
        std::cout << "\n========== SISTEMA DE ASISTENCIA DOCENTE ==========";
        if (minutosSimulados >= 0) {
            std::cout << "\nFecha simulada: " << fechaSimulada.toString()
                      << " | Hora: " << minutosAHora(minutosSimulados);
        }
        std::cout << "\n1. Gestion de docentes\n"
                  << "2. Gestion de materias\n"
                  << "3. Gestion de franjas horarias\n"
                  << "4. Gestion de registros de asistencia\n"
                  << "5. Simular fecha y hora (pruebas)\n"
                  << "6. Ver feriados nacionales\n"
                  << "7. Ver calendario mensual\n"
                  << "0. Salir\n";
        opcion = leerEntero("Opcion: ", 0, 7);
        switch (opcion) {
            case 1: gestionDocentes(); break;
            case 2: gestionMateria(); break;
            case 3: gestionFranja(); break;
            case 4: gestionRegistro(); break;
            case 5: simularHora(); break;
            case 6: mostrarFeriadosAnio(); break;
            case 7: mostrarCalendarioMes(); break;
            default: std::cout << "Hasta luego.\n"; break;
        }
    } while (opcion != 0);
}
