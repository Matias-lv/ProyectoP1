#ifndef TABLAHASH_H
#define TABLAHASH_H

#include <functional>
#include <iostream>
#include <string>
#include "ListaDoble.h"

template <typename T>
class TablaHash {
private:
    int tamanio;
    ListaDoble<T>** cubetas;
    std::function<std::string(T)> clave;
    int cantidad;

    ListaDoble<T>* cubeta(int indice) const {
        return *(cubetas + indice);
    }

    void crearCubetas() {
        cubetas = new ListaDoble<T>*[tamanio];
        for (int i = 0; i < tamanio; ++i) {
            *(cubetas + i) = new ListaDoble<T>();
        }
    }

    void destruirCubetas() {
        for (int i = 0; i < tamanio; ++i) {
            delete cubeta(i);
        }
        delete[] cubetas;
    }

    static int siguientePrimo(int n) {
        if (n < 2) {
            return 2;
        }
        while (true) {
            bool primo = true;
            for (int d = 2; d * d <= n; ++d) {
                if (n % d == 0) {
                    primo = false;
                    break;
                }
            }
            if (primo) {
                return n;
            }
            ++n;
        }
    }

public:
    
    TablaHash(int tam = 101,
              std::function<std::string(T)> fn = std::function<std::string(T)>())
        : tamanio(siguientePrimo(tam)), cubetas(nullptr), clave(fn), cantidad(0) {
        crearCubetas();
    }

    ~TablaHash() {
        destruirCubetas();
    }

    TablaHash(const TablaHash&) = delete;
    TablaHash& operator=(const TablaHash&) = delete;

    int getTamanio() const { return tamanio; }
    ListaDoble<T>** getCubetas() const { return cubetas; }
    std::function<std::string(T)> getClave() const { return clave; }
    void setClave(std::function<std::string(T)> f) { clave = f; }

    void setTamanio(int nuevo) {
        int primo = siguientePrimo(nuevo);
        if (primo == tamanio) {
            return;
        }
        ListaDoble<T> datos;
        for (int i = 0; i < tamanio; ++i) {
            cubeta(i)->mostrar([&](T x) { datos.insertar(x); });
        }
        destruirCubetas();
        tamanio = primo;
        crearCubetas();
        generar(datos);
    }

    int funcionHash(const std::string& k) const {
        unsigned long h = 0;
        for (unsigned char c : k) {
            h = (h * 31 + c) % static_cast<unsigned long>(tamanio);
        }
        return static_cast<int>(h);
    }

    void insertar(T dato) {
        if (!clave) {
            return;
        }
        std::string k = clave(dato);
        if (buscar(k)) {
            return;
        }
        cubeta(funcionHash(k))->insertar(dato);
        ++cantidad;
    }

    Nodo<T>* buscar(const std::string& k) const {
        if (!clave) {
            return nullptr;
        }
        return cubeta(funcionHash(k))->buscar([&](T x) { return clave(x) == k; });
    }

    // Igual que buscar, pero imprime cada paso.
    Nodo<T>* buscarConTraza(const std::string& k) const {
        if (!clave) {
            return nullptr;
        }
        std::cout << "\n--- BUSQUEDA HASH ---\n";
        std::cout << "1. Cedula buscada: " << k << "\n";
        std::cout << "2. Funcion: h = (h * 31 + codigo del caracter) mod " << tamanio << "\n";
        unsigned long h = 0;
        for (unsigned char c : k) {
            unsigned long anterior = h;
            h = (h * 31 + c) % static_cast<unsigned long>(tamanio);
            std::cout << "   '" << c << "': (" << anterior << " * 31 + " << static_cast<int>(c)
                      << ") mod " << tamanio << " = " << h << "\n";
        }
        int indice = static_cast<int>(h);
        std::cout << "3. Indice de cubeta: " << indice << "\n";
        int elementos = cubeta(indice)->cantidad();
        std::cout << "4. Elementos en la cubeta: " << elementos
                  << (elementos > 1 ? " (hay colision)" : "") << "\n";
        int paso = 0;
        Nodo<T>* encontrado = cubeta(indice)->buscar([&](T dato) {
            std::string actual = clave(dato);
            std::cout << "   Comparacion " << ++paso << ": " << actual
                      << (actual == k ? " [COINCIDE]\n" : " [no coincide]\n");
            return actual == k;
        });
        std::cout << "5. Resultado: "
                  << (encontrado ? "docente encontrado.\n" : "docente no encontrado.\n");
        return encontrado;
    }

    bool eliminar(const std::string& k) {
        if (!clave) {
            return false;
        }
        bool ok = cubeta(funcionHash(k))->eliminar([&](T x) { return clave(x) == k; });
        if (ok) {
            --cantidad;
        }
        return ok;
    }

    void generar(const ListaDoble<T>& lista) {
        vaciar();
        lista.mostrar([&](T x) { insertar(x); });
    }

    // Muestra como quedaron repartidas las claves: solo las cubetas ocupadas,
    // con sus claves, y un resumen de colisiones y factor de carga.
    void mostrarTabla() const {
        std::cout << "\n--- TABLA HASH (" << tamanio << " cubetas, encadenamiento) ---\n";
        int usadas = 0;
        int colisiones = 0;
        for (int i = 0; i < tamanio; ++i) {
            int elementos = cubeta(i)->cantidad();
            if (elementos == 0) {
                continue;
            }
            ++usadas;
            colisiones += elementos - 1;
            std::cout << "Cubeta " << i << ": ";
            bool primero = true;
            cubeta(i)->mostrar([&](T dato) {
                std::cout << (primero ? "" : " -> ") << clave(dato);
                primero = false;
            });
            std::cout << (elementos > 1 ? "   (colision)" : "") << "\n";
        }
        std::cout << "Claves: " << cantidad << " | Cubetas ocupadas: " << usadas << " de " << tamanio
                  << " | Colisiones: " << colisiones << " | Factor de carga: " << factorCarga()
                  << "\n";
    }

    double factorCarga() const {
        return static_cast<double>(cantidad) / tamanio;
    }

    void vaciar() {
        for (int i = 0; i < tamanio; ++i) {
            cubeta(i)->vaciar();
        }
        cantidad = 0;
    }
};

#endif
