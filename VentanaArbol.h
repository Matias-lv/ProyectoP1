#ifndef VENTANAARBOL_H
#define VENTANAARBOL_H

#include <string>


struct NodoGrafico {
    std::string texto;      
    bool rojo;              
    int nivel;              
    double columna;         
    int izquierdo;          
    int derecho;            
    const void* origen;    

    NodoGrafico() : rojo(false), nivel(0), columna(0.0), izquierdo(-1), derecho(-1), origen(nullptr) {}
};


struct PasoBusqueda {
    int nodo;        // indice del nodo visitado en el arreglo de NodoGrafico
    int resultado;   // < 0: baja a la izquierda, 0: encontrado, > 0: baja a la derecha

    PasoBusqueda() : nodo(0), resultado(0) {}
};


class VentanaArbol {
public:
    static bool mostrar(const std::string& titulo, const NodoGrafico* nodos, int cantidad,int raiz, int altura);

    static bool mostrarBusqueda(const std::string& titulo, const NodoGrafico* nodos,int cantidad, int raiz, int altura,const PasoBusqueda* pasos, int totalPasos);
};

#endif