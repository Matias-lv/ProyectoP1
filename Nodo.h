#ifndef NODO_H
#define NODO_H

template <typename T>
class Nodo {
private:
    T dato;
    Nodo<T>* siguiente;
    Nodo<T>* anterior;
public:
    explicit Nodo(T valor) : dato(valor), siguiente(nullptr), anterior(nullptr) {}
    T getDato() const { return dato; }
    void setDato(T valor) { dato = valor; }
    Nodo<T>* getSiguiente() const { return siguiente; }
    void setSiguiente(Nodo<T>* valor) { siguiente = valor; }
    Nodo<T>* getAnterior() const { return anterior; }
    void setAnterior(Nodo<T>* valor) { anterior = valor; }
};

#endif
