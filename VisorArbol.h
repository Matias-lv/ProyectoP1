
#ifndef VISORARBOL_H
#define VISORARBOL_H

#include <functional>
#include <iostream>
#include <string>
#include "ArbolRojoNegro.h"
#include "VentanaArbol.h"


class VisorArbol {
private:
    template <typename T>
    static int contar(NodoArbol<T>* nodo) {
        if (nodo == nullptr) {
            return 0;
        }
        return 1 + contar<T>(nodo->getIzquierdo()) + contar<T>(nodo->getDerecho());
    }

    template <typename T>
    static int construir(NodoArbol<T>* nodo, int nivel, int& contador, int& hojas,
                         NodoGrafico* nodos, const std::function<std::string(T)>& etiqueta) {
        if (nodo == nullptr) {
            return -1;
        }
        int izquierdo = construir<T>(nodo->getIzquierdo(), nivel + 1, contador, hojas, nodos,
                                     etiqueta);
        int indice = contador++;
        (nodos + indice)->texto = etiqueta(nodo->getDato());
        (nodos + indice)->rojo = nodo->getRojo();
        (nodos + indice)->nivel = nivel;
        (nodos + indice)->izquierdo = izquierdo;
        (nodos + indice)->origen = nodo;
        int derecho = construir<T>(nodo->getDerecho(), nivel + 1, contador, hojas, nodos,
                                   etiqueta);
        (nodos + indice)->derecho = derecho;

        if (izquierdo < 0 && derecho < 0) {
            (nodos + indice)->columna = hojas++;
        } else if (izquierdo < 0) {
            (nodos + indice)->columna = (nodos + derecho)->columna;
        } else if (derecho < 0) {
            (nodos + indice)->columna = (nodos + izquierdo)->columna;
        } else {
            (nodos + indice)->columna = ((nodos + izquierdo)->columna + (nodos + derecho)->columna) / 2.0;
        }
        return indice;
    }

    static int indiceDe(const NodoGrafico* nodos, int cantidad, const void* origen) {
        for (int i = 0; i < cantidad; ++i) {
            if ((nodos + i)->origen == origen) {
                return i;
            }
        }
        return -1;
    }

public:
    
    template <typename T>
    void mostrarArbol(const ArbolRojoNegro<T>& arbol, std::function<std::string(T)> etiqueta,
                      std::function<void(T)> imprimir) const {
        std::cout << "\nARBOL ROJO-NEGRO\n";
        if (arbol.estaVacio()) {
            std::cout << "Arbol vacio.\n";
            return;
        }
        int cantidad = contar<T>(arbol.getRaiz());
        NodoGrafico* nodos = new NodoGrafico[cantidad];
        int contador = 0;
        int hojas = 0;
        int raiz = construir<T>(arbol.getRaiz(), 0, contador, hojas, nodos, etiqueta);
        int altura = arbol.altura();

        std::cout << "Se abrio la ventana del arbol. Cierrela (Esc) para volver al menu.\n"
                  << std::flush;
        bool abierta = VentanaArbol::mostrar("Árbol rojo-negro de docentes", nodos, cantidad,
                                             raiz, altura);
        delete[] nodos;
        if (!abierta) {
            std::cout << "ERROR: Windows no pudo abrir la ventana grafica.\n";
        }

        std::cout << "Nodos: " << cantidad << " | Altura: " << altura
                  << " | Raiz: " << etiqueta(arbol.getRaiz()->getDato()) << " (negra)\n";
        std::cout << "\nRecorrido inorden (sale ordenado por cedula):\n";
        arbol.inorden([&](T dato) {
            imprimir(dato);
            std::cout << "\n";
        });
    }

    
    template <typename T>
    void mostrarBusqueda(const ArbolRojoNegro<T>& arbol, std::function<int(T)> comparar,
                         std::function<std::string(T)> etiqueta,
                         std::function<void(T)> imprimir) const {
        std::cout << "\n--- BUSQUEDA EN EL ARBOL ROJO-NEGRO ---\n";
        if (arbol.estaVacio()) {
            std::cout << "Arbol vacio.\n";
            return;
        }
        int cantidad = contar<T>(arbol.getRaiz());
        NodoGrafico* nodos = new NodoGrafico[cantidad];
        int contador = 0;
        int hojas = 0;
        int raiz = construir<T>(arbol.getRaiz(), 0, contador, hojas, nodos, etiqueta);
        int altura = arbol.altura();

      
        PasoBusqueda* pasos = new PasoBusqueda[altura];
        int totalPasos = 0;
        NodoArbol<T>* hallado = nullptr;
        NodoArbol<T>* actual = arbol.getRaiz();
        while (actual != nullptr && totalPasos < altura) {
            int resultado = comparar(actual->getDato());
            (pasos + totalPasos)->nodo = indiceDe(nodos, cantidad, actual);
            (pasos + totalPasos)->resultado = resultado;
            ++totalPasos;
            if (resultado == 0) {
                hallado = actual;
                break;
            }
            actual = resultado < 0 ? actual->getIzquierdo() : actual->getDerecho();
        }

        std::cout << "Se abrio la ventana de la busqueda. Avance con la flecha derecha o "
                     "Espacio; cierre con Esc.\n"
                  << std::flush;
        bool abierta = VentanaArbol::mostrarBusqueda("Búsqueda en el árbol rojo-negro", nodos,
                                                     cantidad, raiz, altura, pasos, totalPasos);
        delete[] pasos;
        delete[] nodos;
        if (!abierta) {
            std::cout << "ERROR: Windows no pudo abrir la ventana grafica.\n";
        }

        if (hallado != nullptr) {
            std::cout << "[ENCONTRADO] ";
            imprimir(hallado->getDato());
            std::cout << "\n";
        } else {
            std::cout << "Docente no encontrado: se llego a un hijo vacio.\n";
        }
        std::cout << "Comparaciones: " << totalPasos << "\n";
    }
};

#endif