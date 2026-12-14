#ifndef ARBOLROJONEGRO_H
#define ARBOLROJONEGRO_H

#include <functional>
#include "NodoArbol.h"
#include "ListaDoble.h"

template <typename T>
class ArbolRojoNegro {
private:
    NodoArbol<T>* raiz;
    std::function<bool(T, T)> menorQue;

    // nullptr cuenta como negro.
    static bool esRojo(NodoArbol<T>* n) {
        return n != nullptr && n->getRojo();
    }

    void reemplazarHijo(NodoArbol<T>* viejo, NodoArbol<T>* nuevo) {
        NodoArbol<T>* padre = viejo->getPadre();
        nuevo->setPadre(padre);
        if (padre == nullptr) {
            raiz = nuevo;
        } else if (viejo == padre->getIzquierdo()) {
            padre->setIzquierdo(nuevo);
        } else {
            padre->setDerecho(nuevo);
        }
    }

    void rotarIzquierda(NodoArbol<T>* x) {
        NodoArbol<T>* y = x->getDerecho();
        x->setDerecho(y->getIzquierdo());
        if (y->getIzquierdo() != nullptr) {
            y->getIzquierdo()->setPadre(x);
        }
        reemplazarHijo(x, y);
        y->setIzquierdo(x);
        x->setPadre(y);
    }

    void rotarDerecha(NodoArbol<T>* y) {
        NodoArbol<T>* x = y->getIzquierdo();
        y->setIzquierdo(x->getDerecho());
        if (x->getDerecho() != nullptr) {
            x->getDerecho()->setPadre(y);
        }
        reemplazarHijo(y, x);
        x->setDerecho(y);
        y->setPadre(x);
    }

    void arreglarInsercion(NodoArbol<T>* z) {
        while (esRojo(z->getPadre())) {
            NodoArbol<T>* padre = z->getPadre();
            NodoArbol<T>* abuelo = padre->getPadre();
            bool padreIzquierdo = padre == abuelo->getIzquierdo();
            NodoArbol<T>* tio = padreIzquierdo ? abuelo->getDerecho() : abuelo->getIzquierdo();

            if (esRojo(tio)) {
                padre->setRojo(false);
                tio->setRojo(false);
                abuelo->setRojo(true);
                z = abuelo;
                continue;
            }
            if (padreIzquierdo) {
                if (z == padre->getDerecho()) {
                    z = padre;
                    rotarIzquierda(z);
                }
                z->getPadre()->setRojo(false);
                abuelo->setRojo(true);
                rotarDerecha(abuelo);
            } else {
                if (z == padre->getIzquierdo()) {
                    z = padre;
                    rotarDerecha(z);
                }
                z->getPadre()->setRojo(false);
                abuelo->setRojo(true);
                rotarIzquierda(abuelo);
            }
        }
        raiz->setRojo(false);
    }

    void insertar(T dato) {
        NodoArbol<T>* padre = nullptr;
        NodoArbol<T>* actual = raiz;
        while (actual != nullptr) {
            padre = actual;
            if (menorQue(dato, actual->getDato())) {
                actual = actual->getIzquierdo();
            } else if (menorQue(actual->getDato(), dato)) {
                actual = actual->getDerecho();
            } else {
                return;
            }
        }
        NodoArbol<T>* nuevo = new NodoArbol<T>(dato);
        nuevo->setPadre(padre);
        if (padre == nullptr) {
            raiz = nuevo;
        } else if (menorQue(dato, padre->getDato())) {
            padre->setIzquierdo(nuevo);
        } else {
            padre->setDerecho(nuevo);
        }
        arreglarInsercion(nuevo);
    }

    void inordenRec(NodoArbol<T>* n, const std::function<void(T)>& visitar) const {
        if (n == nullptr) {
            return;
        }
        inordenRec(n->getIzquierdo(), visitar);
        visitar(n->getDato());
        inordenRec(n->getDerecho(), visitar);
    }

    void vaciarRec(NodoArbol<T>* n) {
        if (n == nullptr) {
            return;
        }
        vaciarRec(n->getIzquierdo());
        vaciarRec(n->getDerecho());
        delete n;
    }

    int alturaRec(NodoArbol<T>* n) const {
        if (n == nullptr) {
            return 0;
        }
        int izquierda = alturaRec(n->getIzquierdo());
        int derecha = alturaRec(n->getDerecho());
        return 1 + (izquierda > derecha ? izquierda : derecha);
    }

public:
    explicit ArbolRojoNegro(std::function<bool(T, T)> comparar)
        : raiz(nullptr), menorQue(comparar) {}

    ~ArbolRojoNegro() {
        vaciar();
    }

    ArbolRojoNegro(const ArbolRojoNegro&) = delete;
    ArbolRojoNegro& operator=(const ArbolRojoNegro&) = delete;

    bool estaVacio() const {
        return raiz == nullptr;
    }

    NodoArbol<T>* getRaiz() const {
        return raiz;
    }

    void setRaiz(NodoArbol<T>* n) {
        raiz = n;
        if (raiz != nullptr) {
            raiz->setPadre(nullptr);
            raiz->setRojo(false);
        }
    }

    // comparar(dato) < 0: buscar a la izquierda; > 0: a la derecha; 0: encontrado.
    NodoArbol<T>* buscar(std::function<int(T)> comparar) const {
        NodoArbol<T>* actual = raiz;
        while (actual != nullptr) {
            int resultado = comparar(actual->getDato());
            if (resultado == 0) {
                return actual;
            }
            actual = resultado < 0 ? actual->getIzquierdo() : actual->getDerecho();
        }
        return nullptr;
    }

    int altura() const {
        return alturaRec(raiz);
    }

    void inorden(std::function<void(T)> visitar) const {
        inordenRec(raiz, visitar);
    }

    void generar(ListaDoble<T>& lista) {
        vaciar();
        lista.mostrar([&](T dato) { insertar(dato); });
    }

    void vaciar() {
        vaciarRec(raiz);
        raiz = nullptr;
    }
};

#endif
