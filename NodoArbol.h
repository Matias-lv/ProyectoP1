#ifndef NODOARBOL_H
#define NODOARBOL_H

template <typename T>
class NodoArbol {
private:
    T dato;
    bool rojo;
    NodoArbol<T>* izquierdo;
    NodoArbol<T>* derecho;
    NodoArbol<T>* padre;
public:
    explicit NodoArbol(T valor) : dato(valor), rojo(true), izquierdo(nullptr), derecho(nullptr), padre(nullptr) {}
    ~NodoArbol() = default;
    T getDato() const { return dato; }
    void setDato(T v) { dato=v; }
    bool getRojo() const { return rojo; }
    void setRojo(bool v) { rojo=v; }
    NodoArbol<T>* getIzquierdo() const { return izquierdo; }
    void setIzquierdo(NodoArbol<T>* v) { izquierdo=v; }
    NodoArbol<T>* getDerecho() const { return derecho; }
    void setDerecho(NodoArbol<T>* v) { derecho=v; }
    NodoArbol<T>* getPadre() const { return padre; }
    void setPadre(NodoArbol<T>* v) { padre=v; }
};
#endif
