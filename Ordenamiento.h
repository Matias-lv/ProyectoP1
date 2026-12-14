#ifndef ORDENAMIENTO_H
#define ORDENAMIENTO_H

#include <functional>
#include <string>
#include "ListaDoble.h"

// Los arreglos dinámicos se recorren con aritmética de punteros.
template <typename T>
class Ordenamiento {
public:
    static T* aArreglo(const ListaDoble<T>& lista) {
        T* a = new T[lista.cantidad()];
        T* actual = a;
        lista.mostrar([&](T x) { *actual++ = x; });
        return a;
    }

    static void conteoDirecto(T* a, int n, int maximo, std::function<int(T)> clave) {
        if (!a || n < 2 || maximo < 0) {
            return;
        }
       
        auto limitada = [&](T x) {
            int k = clave(x);
            if (k < 0) {
                return 0;
            }
            return k > maximo ? maximo : k;
        };
        int* c = new int[maximo + 1]();
        T* salida = new T[n];
        for (int i = 0; i < n; ++i) {
            ++*(c + limitada(*(a + i)));
        }
        for (int i = 1; i <= maximo; ++i) {
            *(c + i) += *(c + i - 1);
        }
        for (int i = n - 1; i >= 0; --i) {
            int posicion = --*(c + limitada(*(a + i)));
            *(salida + posicion) = *(a + i);
        }
        for (int i = 0; i < n; ++i) {
            *(a + i) = *(salida + i);
        }
        delete[] c;
        delete[] salida;
    }

    static void conteoPorDigitos(T* a, int n, std::function<std::string(T)> clave) {
        if (!a || n < 2) {
            return;
        }
        for (int pos = 9; pos >= 0; --pos) {
            conteoDirecto(a, n, 9, [&](T x) {
                std::string k = clave(x);
                std::size_t p = static_cast<std::size_t>(pos);
                return p < k.size() ? k.at(p) - '0' : 0;
            });
        }
    }

    static void mostrar(T* a, int n, std::function<void(T)> imprimir) {
        for (int i = 0; i < n; ++i) {
            imprimir(*(a + i));
        }
    }
};

#endif
