#include "Sistema.h"

#ifdef _WIN32
#include <windows.h>
#endif

static void configurarConsola() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    HANDLE salida = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    if (GetConsoleMode(salida, &modo)) {
        SetConsoleMode(salida, modo | 0x0004);  // ENABLE_VIRTUAL_TERMINAL_PROCESSING
    }
#endif
}

int main() {
    configurarConsola();
    Sistema sistema;
    sistema.menu();
    return 0;
}
