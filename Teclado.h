#ifndef TECLADO_H
#define TECLADO_H

#include <windows.h>
#include <iostream>
#include <string>
#include "Validaciones.h"

// Toda la lectura del sistema pasa por esta clase: solo se muestra lo permitido.
class Teclado {
private:
    // Letras españolas fuera de ASCII (códigos Unicode).
    static bool esLetraEspecial(unsigned int c) {
        switch (c) {
            case 0x00C1: case 0x00C9: case 0x00CD: case 0x00D3: case 0x00DA:
            case 0x00DC: case 0x00D1:
            case 0x00E1: case 0x00E9: case 0x00ED: case 0x00F3: case 0x00FA:
            case 0x00FC: case 0x00F1:
                return true;
            default:
                return false;
        }
    }

    static std::string aUtf8(unsigned int c) {
        std::string salida;
        if (c < 0x80) {
            salida += static_cast<char>(c);
        } else {
            salida += static_cast<char>(0xC0 | (c >> 6));
            salida += static_cast<char>(0x80 | (c & 0x3F));
        }
        return salida;
    }

    // Borra una letra completa, aunque ocupe dos bytes en UTF-8.
    static void borrarUltima(std::string& texto) {
        while (!texto.empty()) {
            unsigned char byte = static_cast<unsigned char>(texto.back());
            texto.pop_back();
            if ((byte & 0xC0) != 0x80) {
                break;
            }
        }
    }

    // Devuelve la tecla pulsada (Unicode). Las teclas especiales
    // (flechas, F1, Shift solo, etc.) se ignoran y se sigue esperando.
    static unsigned int leerTecla() {
        HANDLE entrada = GetStdHandle(STD_INPUT_HANDLE);
        INPUT_RECORD registro;
        DWORD leidos;

        while (true) {
            if (!ReadConsoleInputW(entrada, &registro, 1, &leidos) || leidos == 0) {
                continue;
            }
            if (registro.EventType != KEY_EVENT || !registro.Event.KeyEvent.bKeyDown) {
                continue;
            }
            wchar_t c = registro.Event.KeyEvent.uChar.UnicodeChar;
            if (c == 0) {
                continue;
            }
            return static_cast<unsigned int>(c);
        }
    }

    static std::string leerFiltrado(const std::string& mensaje, int maximo, bool numeros) {
        std::string texto;
        int letras = 0;
        std::cout << mensaje << std::flush;

        while (true) {
            unsigned int c = leerTecla();

            if (c == 13) {
                if (!texto.empty() && texto.back() == ' ') {
                    texto.pop_back();
                    --letras;
                }
                if (texto.empty()) {
                    std::cout << "\nNo puede dejar el campo vacio.\n" << mensaje << std::flush;
                    continue;
                }
                std::cout << "\n";
                return texto;
            }

            if (c == 8) {
                if (!texto.empty()) {
                    borrarUltima(texto);
                    --letras;
                    std::cout << "\b \b" << std::flush;
                }
                continue;
            }

            bool esDigito = c >= '0' && c <= '9';
            bool esLetra = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
                           || esLetraEspecial(c);
            bool permitido = numeros ? esDigito : (esLetra || c == ' ');

            if (!permitido || letras >= maximo) {
                continue;
            }
            if (c == ' ' && (texto.empty() || texto.back() == ' ')) {
                continue;
            }

            std::string caracter = aUtf8(c);
            texto += caracter;
            ++letras;
            std::cout << caracter << std::flush;
        }
    }

public:
    static std::string ingresarNumeros(const std::string& mensaje, int maximo) {
        return leerFiltrado(mensaje, maximo, true);
    }

    static std::string ingresarLetras(const std::string& mensaje, int maximo) {
        while (true) {
            std::string texto = leerFiltrado(mensaje, maximo, false);
            if (Validaciones::nombreValido(texto)) {
                return texto;
            }
            std::cout << "Ingrese solamente letras y espacios.\n";
        }
    }

    static int ingresarEntero(const std::string& mensaje, int maximo) {
        // Máximo 9 dígitos para que stoi no se desborde.
        int limite = maximo > 9 ? 9 : maximo;
        while (true) {
            try {
                return std::stoi(ingresarNumeros(mensaje, limite));
            } catch (const std::exception&) {
                std::cout << "Numero no valido.\n";
            }
        }
    }

    static int ingresarEntero(const std::string& mensaje, int minimo, int maximo) {
        int digitos = static_cast<int>(std::to_string(maximo).size());
        while (true) {
            int numero = ingresarEntero(mensaje, digitos);
            if (numero >= minimo && numero <= maximo) {
                return numero;
            }
            std::cout << "Ingrese un numero entre " << minimo << " y " << maximo << ".\n";
        }
    }

    static bool confirmar(const std::string& mensaje) {
        std::cout << mensaje << " (S/N): " << std::flush;
        while (true) {
            unsigned int c = leerTecla();
            if (c == 'S' || c == 's') {
                std::cout << "S\n";
                return true;
            }
            if (c == 'N' || c == 'n') {
                std::cout << "N\n";
                return false;
            }
        }
    }
};

#endif
