#include "VentanaArbol.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cmath>
#include <sstream>


#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL 0x020A
#endif

namespace {

// Medidas del "mundo": el arbol se dibuja con estas medidas y luego se escala con el zoom.
const int ANCHO_NODO = 100;
const int ALTO_NODO = 36;
const int SEPARACION_X = 110;
const int SEPARACION_Y = 84;
const int MARGEN = 40;
const int ALTO_PANEL = 84;   // franja de texto inferior (en pixeles de pantalla)

struct Estado {
    std::string titulo;
    const NodoGrafico* nodos;
    int cantidad;
    int raiz;
    int altura;
    const PasoBusqueda* pasos;
    int totalPasos;
    int pasoActual;          // cuantos pasos de la busqueda se muestran (1..totalPasos)
    double zoom;
    double panX;
    double panY;
    bool vistaAutomatica;    // true: se ajusta sola al tamano de la ventana
    bool arrastrando;
    int ratonX;
    int ratonY;

    Estado()
        : nodos(nullptr), cantidad(0), raiz(0), altura(0), pasos(nullptr), totalPasos(0),
          pasoActual(0), zoom(1.0), panX(0.0), panY(0.0), vistaAutomatica(true),
          arrastrando(false), ratonX(0), ratonY(0) {}
};

// Ventana Actual modificacion 
Estado* estadoActual = nullptr;



int redondear(double valor) {
    return static_cast<int>(std::floor(valor + 0.5));
}

int grosor(double base, double zoom) {
    int g = redondear(base * zoom);
    return g < 1 ? 1 : g;
}

std::string aTexto(int numero) {
    std::ostringstream salida;
    salida << numero;
    return salida.str();
}

std::wstring aAncho(const std::string& texto) {
    if (texto.empty()) {
        return std::wstring();
    }
    int largo = static_cast<int>(texto.size());
    int necesarios = MultiByteToWideChar(CP_UTF8, 0, texto.c_str(), largo, nullptr, 0);
    if (necesarios <= 0) {
        return std::wstring();
    }
    std::wstring resultado(static_cast<std::size_t>(necesarios), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, texto.c_str(), largo, &resultado.front(), necesarios);
    return resultado;
}

HFONT crearFuente(int altura, bool negrita) {
    return CreateFontW(-altura, 0, 0, 0, negrita ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
}

RECT crearRect(int izquierda, int arriba, int derecha, int abajo) {
    RECT r;
    r.left = izquierda;
    r.top = arriba;
    r.right = derecha;
    r.bottom = abajo;
    return r;
}

void escribir(HDC hdc, HFONT fuente, const std::string& texto, RECT area, UINT formato,
              COLORREF color) {
    std::wstring ancho = aAncho(texto);
    HGDIOBJ anterior = SelectObject(hdc, fuente);
    SetTextColor(hdc, color);
    DrawTextW(hdc, ancho.c_str(), static_cast<int>(ancho.size()), &area, formato | DT_NOPREFIX);
    SelectObject(hdc, anterior);
}



// Caja de un nodo en pantalla. La columna la calcula VisorArbol: las hojas van en
// casillas consecutivas y cada padre queda centrado sobre sus hijos.
RECT cajaNodo(const Estado& e, int indice) {
    double mundoX = MARGEN + (e.nodos + indice)->columna * SEPARACION_X;
    double mundoY = MARGEN + static_cast<double>((e.nodos + indice)->nivel) * SEPARACION_Y;
    RECT r;
    r.left = redondear(e.panX + mundoX * e.zoom);
    r.top = redondear(e.panY + mundoY * e.zoom);
    r.right = redondear(e.panX + (mundoX + ANCHO_NODO) * e.zoom);
    r.bottom = redondear(e.panY + (mundoY + ALTO_NODO) * e.zoom);
    return r;
}

// Centra el arbol completo en la ventana. Si no cabe con un zoom legible,
// se deja el zoom minimo legible centrado en la raiz (el resto se alcanza arrastrando).
void ajustarVista(Estado& e, int ancho, int alto) {
    int altoArea = alto - ALTO_PANEL;
    if (ancho < 1 || altoArea < 1 || e.cantidad < 1) {
        return;
    }
    const double zoomLegible = 0.45;
    const double zoomMaximo = 1.5;
    double ultimaColumna = 0.0;
    for (int i = 0; i < e.cantidad; ++i) {
        if ((e.nodos + i)->columna > ultimaColumna) {
            ultimaColumna = (e.nodos + i)->columna;
        }
    }
    double lienzoAncho = 2.0 * MARGEN + ultimaColumna * SEPARACION_X + ANCHO_NODO;
    double lienzoAlto = 2.0 * MARGEN + (e.altura - 1) * SEPARACION_Y + ALTO_NODO;
    double zx = ancho / lienzoAncho;
    double zy = altoArea / lienzoAlto;
    double z = zx < zy ? zx : zy;
    if (z > zoomMaximo) {
        z = zoomMaximo;
    }
    e.zoom = z;
    if (z < zoomLegible) {
        e.zoom = zoomLegible;
        double centroRaiz = MARGEN + (e.nodos + e.raiz)->columna * SEPARACION_X + ANCHO_NODO / 2.0;
        e.panX = ancho / 2.0 - centroRaiz * e.zoom;
        e.panY = 0.0;
    } else {
        e.panX = (ancho - lienzoAncho * z) / 2.0;
        e.panY = (altoArea - lienzoAlto * z) / 2.0;
    }
}



bool visitado(const Estado& e, int indice) {
    for (int k = 0; k < e.pasoActual && k < e.totalPasos; ++k) {
        if ((e.pasos + k)->nodo == indice) {
            return true;
        }
    }
    return false;
}

bool esNodoActual(const Estado& e, int indice) {
    return e.totalPasos > 0 && e.pasoActual > 0 && (e.pasos + e.pasoActual - 1)->nodo == indice;
}

// Texto principal del panel inferior; "color" devuelve el color del texto.
std::string lineaPrincipal(const Estado& e, COLORREF& color) {
    color = RGB(30, 30, 40);
    if (e.totalPasos == 0) {
        return "Nodos: " + aTexto(e.cantidad) + "   |   Altura: " + aTexto(e.altura)
               + "   |   Raíz: " + (e.nodos + e.raiz)->texto + " (negra)";
    }
    const PasoBusqueda& paso = *(e.pasos + e.pasoActual - 1);
    std::string texto = "Paso " + aTexto(e.pasoActual) + " de " + aTexto(e.totalPasos)
                        + ": se compara con " + (e.nodos + paso.nodo)->texto;
    if (paso.resultado == 0) {
        color = RGB(25, 125, 50);
        return texto + "  →  coincide: ¡ENCONTRADO!";
    }
    if (paso.resultado < 0) {
        texto += "  →  la cédula buscada es menor: baja a la IZQUIERDA";
    } else {
        texto += "  →  la cédula buscada es mayor: baja a la DERECHA";
    }
    if (e.pasoActual == e.totalPasos) {
        color = RGB(190, 30, 40);
        texto += ". Ese hijo está vacío: docente NO encontrado.";
    }
    return texto;
}

std::string lineaAyuda(const Estado& e) {
    if (e.totalPasos == 0) {
        return "Rueda del ratón: zoom   |   Arrastrar: mover   |   F: ajustar a la ventana"
               "   |   Esc: cerrar";
    }
    return "→ / Espacio: siguiente paso   |   ←: paso anterior   |   Rueda: zoom"
           "   |   Arrastrar: mover   |   F: ajustar   |   Esc: cerrar";
}

// ---------- dibujo ----------

// Linea entre un nodo y uno de sus hijos (hijo < 0 significa que no existe).
void dibujarRama(HDC hdc, const Estado& e, int padre, int hijo, HPEN aristaNormal,
                 HPEN aristaRuta) {
    if (hijo < 0) {
        return;
    }
    RECT origen = cajaNodo(e, padre);
    RECT destino = cajaNodo(e, hijo);
    bool enRuta = e.totalPasos > 0 && visitado(e, padre) && visitado(e, hijo);
    SelectObject(hdc, enRuta ? aristaRuta : aristaNormal);
    MoveToEx(hdc, (origen.left + origen.right) / 2, origen.bottom, nullptr);
    LineTo(hdc, (destino.left + destino.right) / 2, destino.top);
}

void dibujarArbol(HDC hdc, const Estado& e, int ancho, int altoArea) {
    const double z = e.zoom;
    HPEN aristaNormal = CreatePen(PS_SOLID, grosor(2.0, z), RGB(140, 146, 158));
    HPEN aristaRuta = CreatePen(PS_SOLID, grosor(4.0, z), RGB(255, 170, 0));
    HPEN bordeNormal = CreatePen(PS_SOLID, grosor(2.0, z), RGB(15, 15, 20));
    HPEN bordeRuta = CreatePen(PS_SOLID, grosor(4.0, z), RGB(255, 170, 0));
    HPEN bordeActual = CreatePen(PS_SOLID, grosor(5.0, z), RGB(33, 150, 243));
    HPEN bordeHallado = CreatePen(PS_SOLID, grosor(5.0, z), RGB(46, 160, 67));
    HBRUSH rojo = CreateSolidBrush(RGB(205, 32, 44));
    HBRUSH negro = CreateSolidBrush(RGB(32, 32, 38));
    int alturaLetra = redondear(15.0 * z);
    HFONT fuenteNodo = crearFuente(alturaLetra < 8 ? 8 : alturaLetra, true);
    HFONT fuenteLeyenda = crearFuente(15, false);

    HGDIOBJ lapizOriginal = SelectObject(hdc, aristaNormal);
    HGDIOBJ pincelOriginal = SelectObject(hdc, rojo);

    // Ramas: primero, para que los nodos queden encima.
    for (int i = 0; i < e.cantidad; ++i) {
        dibujarRama(hdc, e, i, (e.nodos + i)->izquierdo, aristaNormal, aristaRuta);
        dibujarRama(hdc, e, i, (e.nodos + i)->derecho, aristaNormal, aristaRuta);
    }

    // Nodos: cada uno con su color real.
    int radio = redondear(14.0 * z);
    for (int i = 0; i < e.cantidad; ++i) {
        RECT caja = cajaNodo(e, i);
        if (caja.right < 0 || caja.left > ancho || caja.bottom < 0 || caja.top > altoArea) {
            continue;
        }
        HPEN borde = bordeNormal;
        if (esNodoActual(e, i)) {
            borde = (e.pasos + e.pasoActual - 1)->resultado == 0 ? bordeHallado : bordeActual;
        } else if (visitado(e, i)) {
            borde = bordeRuta;
        }
        SelectObject(hdc, (e.nodos + i)->rojo ? rojo : negro);
        SelectObject(hdc, borde);
        RoundRect(hdc, caja.left, caja.top, caja.right, caja.bottom, radio, radio);
        escribir(hdc, fuenteNodo, (e.nodos + i)->texto, caja,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE, RGB(255, 255, 255));
    }

    // Leyenda de colores (siempre en la esquina superior izquierda).
    SelectObject(hdc, bordeNormal);
    SelectObject(hdc, rojo);
    RoundRect(hdc, 14, 12, 36, 30, 6, 6);
    escribir(hdc, fuenteLeyenda, "Rojo", crearRect(42, 10, 100, 32),
             DT_LEFT | DT_VCENTER | DT_SINGLELINE, RGB(60, 60, 70));
    SelectObject(hdc, negro);
    RoundRect(hdc, 100, 12, 122, 30, 6, 6);
    escribir(hdc, fuenteLeyenda, "Negro", crearRect(128, 10, 190, 32),
             DT_LEFT | DT_VCENTER | DT_SINGLELINE, RGB(60, 60, 70));

    // Se devuelven los objetos originales antes de borrar los propios.
    SelectObject(hdc, lapizOriginal);
    SelectObject(hdc, pincelOriginal);
    DeleteObject(aristaNormal);
    DeleteObject(aristaRuta);
    DeleteObject(bordeNormal);
    DeleteObject(bordeRuta);
    DeleteObject(bordeActual);
    DeleteObject(bordeHallado);
    DeleteObject(rojo);
    DeleteObject(negro);
    DeleteObject(fuenteNodo);
    DeleteObject(fuenteLeyenda);
}

void dibujarPanel(HDC hdc, const Estado& e, int ancho, int alto) {
    int arriba = alto - ALTO_PANEL;
    RECT panel = crearRect(0, arriba, ancho, alto);
    HBRUSH blanco = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(hdc, &panel, blanco);
    DeleteObject(blanco);

    HPEN linea = CreatePen(PS_SOLID, 1, RGB(200, 204, 212));
    HGDIOBJ lapizOriginal = SelectObject(hdc, linea);
    MoveToEx(hdc, 0, arriba, nullptr);
    LineTo(hdc, ancho, arriba);
    SelectObject(hdc, lapizOriginal);
    DeleteObject(linea);

    HFONT fuenteTitulo = crearFuente(18, true);
    HFONT fuenteAyuda = crearFuente(14, false);
    COLORREF colorLinea = RGB(30, 30, 40);
    std::string principal = lineaPrincipal(e, colorLinea);
    escribir(hdc, fuenteTitulo, principal, crearRect(16, arriba + 8, ancho - 16, arriba + 50),
             DT_LEFT | DT_WORDBREAK, colorLinea);
    escribir(hdc, fuenteAyuda, lineaAyuda(e), crearRect(16, arriba + 54, ancho - 16, alto - 4),
             DT_LEFT | DT_SINGLELINE, RGB(110, 115, 125));
    DeleteObject(fuenteTitulo);
    DeleteObject(fuenteAyuda);
}

void dibujarTodo(HDC hdc, const Estado& e, int ancho, int alto) {
    RECT todo = crearRect(0, 0, ancho, alto);
    HBRUSH fondo = CreateSolidBrush(RGB(247, 248, 250));
    FillRect(hdc, &todo, fondo);
    DeleteObject(fondo);
    SetBkMode(hdc, TRANSPARENT);

    int altoArea = alto - ALTO_PANEL;
    HRGN region = CreateRectRgn(0, 0, ancho, altoArea);
    SelectClipRgn(hdc, region);
    dibujarArbol(hdc, e, ancho, altoArea);
    SelectClipRgn(hdc, nullptr);
    DeleteObject(region);

    dibujarPanel(hdc, e, ancho, alto);
}



void alPintar(HWND ventana, const Estado& e) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(ventana, &ps);
    RECT cliente;
    GetClientRect(ventana, &cliente);
    int ancho = static_cast<int>(cliente.right - cliente.left);
    int alto = static_cast<int>(cliente.bottom - cliente.top);
    if (ancho > 0 && alto > 0) {
        // Doble buffer: se dibuja fuera de pantalla y se copia de una vez (sin parpadeo).
        HDC memoria = CreateCompatibleDC(hdc);
        HBITMAP lienzo = CreateCompatibleBitmap(hdc, ancho, alto);
        HGDIOBJ anterior = SelectObject(memoria, lienzo);
        dibujarTodo(memoria, e, ancho, alto);
        BitBlt(hdc, 0, 0, ancho, alto, memoria, 0, 0, SRCCOPY);
        SelectObject(memoria, anterior);
        DeleteObject(lienzo);
        DeleteDC(memoria);
    }
    EndPaint(ventana, &ps);
}

void alPresionarTecla(HWND ventana, Estado& e, int tecla) {
    bool hayBusqueda = e.totalPasos > 0;
    switch (tecla) {
        case VK_ESCAPE:
            DestroyWindow(ventana);
            return;
        case VK_RIGHT:
        case VK_SPACE:
        case VK_RETURN:
            if (hayBusqueda && e.pasoActual < e.totalPasos) {
                ++e.pasoActual;
            }
            break;
        case VK_LEFT:
            if (hayBusqueda && e.pasoActual > 1) {
                --e.pasoActual;
            }
            break;
        case VK_HOME:
            if (hayBusqueda) {
                e.pasoActual = 1;
            }
            break;
        case VK_END:
            if (hayBusqueda) {
                e.pasoActual = e.totalPasos;
            }
            break;
        case 'F': {
            RECT cliente;
            GetClientRect(ventana, &cliente);
            e.vistaAutomatica = true;
            ajustarVista(e, static_cast<int>(cliente.right), static_cast<int>(cliente.bottom));
            break;
        }
        default:
            break;
    }
    InvalidateRect(ventana, nullptr, FALSE);
}

void alUsarRueda(HWND ventana, Estado& e, WPARAM w, LPARAM l) {
    short giro = static_cast<short>(HIWORD(w));
    POINT cursor;
    cursor.x = static_cast<short>(LOWORD(l));   // la rueda informa coordenadas de pantalla
    cursor.y = static_cast<short>(HIWORD(l));
    ScreenToClient(ventana, &cursor);

    double factor = giro > 0 ? 1.15 : 1.0 / 1.15;
    double nuevo = e.zoom * factor;
    if (nuevo < 0.1) {
        nuevo = 0.1;
    }
    if (nuevo > 3.0) {
        nuevo = 3.0;
    }
    // El punto bajo el cursor se queda quieto mientras se acerca o se aleja.
    double razon = nuevo / e.zoom;
    e.panX = cursor.x - (cursor.x - e.panX) * razon;
    e.panY = cursor.y - (cursor.y - e.panY) * razon;
    e.zoom = nuevo;
    e.vistaAutomatica = false;
    InvalidateRect(ventana, nullptr, FALSE);
}

LRESULT CALLBACK procesarMensaje(HWND ventana, UINT mensaje, WPARAM w, LPARAM l) {
    Estado* e = estadoActual;
    if (e == nullptr) {
        return DefWindowProcW(ventana, mensaje, w, l);
    }
    switch (mensaje) {
        case WM_PAINT:
            alPintar(ventana, *e);
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_SIZE:
            if (e->vistaAutomatica) {
                ajustarVista(*e, LOWORD(l), HIWORD(l));
            }
            InvalidateRect(ventana, nullptr, FALSE);
            return 0;
        case WM_KEYDOWN:
            alPresionarTecla(ventana, *e, static_cast<int>(w));
            return 0;
        case WM_MOUSEWHEEL:
            alUsarRueda(ventana, *e, w, l);
            return 0;
        case WM_LBUTTONDOWN:
            e->arrastrando = true;
            e->ratonX = static_cast<short>(LOWORD(l));
            e->ratonY = static_cast<short>(HIWORD(l));
            SetCapture(ventana);
            return 0;
        case WM_MOUSEMOVE:
            if (e->arrastrando) {
                int x = static_cast<short>(LOWORD(l));
                int y = static_cast<short>(HIWORD(l));
                e->panX += x - e->ratonX;
                e->panY += y - e->ratonY;
                e->ratonX = x;
                e->ratonY = y;
                e->vistaAutomatica = false;
                InvalidateRect(ventana, nullptr, FALSE);
            }
            return 0;
        case WM_LBUTTONUP:
            if (e->arrastrando) {
                e->arrastrando = false;
                ReleaseCapture();
            }
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(ventana, mensaje, w, l);
    }
}

// Crea la ventana, corre el ciclo de mensajes y vuelve cuando el usuario la cierra.
bool abrir(Estado& e) {
    HINSTANCE instancia = GetModuleHandleW(nullptr);
    const wchar_t* nombreClase = L"VentanaArbolRojoNegro";

    WNDCLASSEXW clase;
    ZeroMemory(&clase, sizeof(clase));
    clase.cbSize = sizeof(clase);
    clase.style = CS_HREDRAW | CS_VREDRAW;
    clase.lpfnWndProc = procesarMensaje;
    clase.hInstance = instancia;
    clase.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));   // IDC_ARROW
    clase.lpszClassName = nombreClase;
    if (!RegisterClassExW(&clase)) {
        return false;
    }

    int pantallaAncho = GetSystemMetrics(SM_CXSCREEN);
    int pantallaAlto = GetSystemMetrics(SM_CYSCREEN);
    int ancho = pantallaAncho * 9 / 10;
    int alto = pantallaAlto * 85 / 100;
    if (ancho > 1500) {
        ancho = 1500;
    }
    if (alto > 900) {
        alto = 900;
    }

    // Al cerrar la ventana se devuelve el foco a la consola.
    HWND anterior = GetForegroundWindow();
    estadoActual = &e;
    HWND ventana = CreateWindowExW(0, nombreClase, aAncho(e.titulo).c_str(), WS_OVERLAPPEDWINDOW,
                                   (pantallaAncho - ancho) / 2, (pantallaAlto - alto) / 2,
                                   ancho, alto, nullptr, nullptr, instancia, nullptr);
    if (ventana == nullptr) {
        estadoActual = nullptr;
        UnregisterClassW(nombreClase, instancia);
        return false;
    }
    RECT cliente;
    GetClientRect(ventana, &cliente);
    ajustarVista(e, static_cast<int>(cliente.right), static_cast<int>(cliente.bottom));
    ShowWindow(ventana, SW_SHOW);
    UpdateWindow(ventana);
    SetForegroundWindow(ventana);

    MSG mensaje;
    while (GetMessageW(&mensaje, nullptr, 0, 0) > 0) {
        TranslateMessage(&mensaje);
        DispatchMessageW(&mensaje);
    }

    estadoActual = nullptr;
    UnregisterClassW(nombreClase, instancia);
    if (anterior != nullptr && IsWindow(anterior)) {
        SetForegroundWindow(anterior);
    }
    return true;
}

}  // namespace

bool VentanaArbol::mostrar(const std::string& titulo, const NodoGrafico* nodos, int cantidad,
                           int raiz, int altura) {
    if (nodos == nullptr || cantidad < 1) {
        return false;
    }
    Estado estado;
    estado.titulo = titulo;
    estado.nodos = nodos;
    estado.cantidad = cantidad;
    estado.raiz = raiz;
    estado.altura = altura;
    return abrir(estado);
}

bool VentanaArbol::mostrarBusqueda(const std::string& titulo, const NodoGrafico* nodos,
                                   int cantidad, int raiz, int altura,
                                   const PasoBusqueda* pasos, int totalPasos) {
    if (nodos == nullptr || cantidad < 1 || pasos == nullptr || totalPasos < 1) {
        return false;
    }
    Estado estado;
    estado.titulo = titulo;
    estado.nodos = nodos;
    estado.cantidad = cantidad;
    estado.raiz = raiz;
    estado.altura = altura;
    estado.pasos = pasos;
    estado.totalPasos = totalPasos;
    estado.pasoActual = 1;
    return abrir(estado);
}