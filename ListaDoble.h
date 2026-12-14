#ifndef LISTADOBLE_H
#define LISTADOBLE_H

#include <functional>
#include "Nodo.h"

template <typename T>
class ListaDoble {
private:
    Nodo<T>* cabeza;
    Nodo<T>* cola;
public:
    ListaDoble() : cabeza(nullptr), cola(nullptr) {}
    ~ListaDoble() { vaciar(); }
    ListaDoble(const ListaDoble&) = delete;
    ListaDoble& operator=(const ListaDoble&) = delete;

    bool estaVacia() const { return cabeza == nullptr; }
    Nodo<T>* getCabeza() const { return cabeza; }
    Nodo<T>* getCola() const { return cola; }

    void insertar(T dato) {
        Nodo<T>* nuevo = new Nodo<T>(dato);
        if (estaVacia()) cabeza = cola = nuevo;
        else {
            cola->setSiguiente(nuevo);
            nuevo->setAnterior(cola);
            cola = nuevo;
        }
    }

    Nodo<T>* buscar(std::function<bool(T)> criterio) const {
        Nodo<T>* actual = cabeza;
        while (actual != nullptr) {
            if (criterio(actual->getDato())) return actual;
            actual = actual->getSiguiente();
        }
        return nullptr;
    }

    bool eliminar(std::function<bool(T)> criterio) {
        Nodo<T>* actual = buscar(criterio);
        if (!actual) return false;
        Nodo<T>* ant = actual->getAnterior();
        Nodo<T>* sig = actual->getSiguiente();
        if (ant) ant->setSiguiente(sig); else cabeza = sig;
        if (sig) sig->setAnterior(ant); else cola = ant;
        delete actual;
        return true;
    }

    void mostrar(std::function<void(T)> imprimir) const {
        Nodo<T>* actual = cabeza;
        while (actual) {
            imprimir(actual->getDato());
            actual = actual->getSiguiente();
        }
    }

    int cantidad() const {
        int total = 0;
        for (Nodo<T>* n = cabeza; n; n = n->getSiguiente()) ++total;
        return total;
    }

    void vaciar() {
        Nodo<T>* actual = cabeza;
        while (actual) {
            Nodo<T>* sig = actual->getSiguiente();
            delete actual;
            actual = sig;
        }
        cabeza = cola = nullptr;
    }
};

#endif
