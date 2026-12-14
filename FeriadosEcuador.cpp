#include "FeriadosEcuador.h"

// Domingo de Pascua (algoritmo gregoriano anónimo)
Fecha FeriadosEcuador::pascua(int y) {
    int a = y % 19;
    int b = y / 100;
    int c = y % 100;
    int d = b / 4;
    int e = b % 4;
    int f = (b + 8) / 25;
    int g = (b - f + 1) / 3;
    int h = (19 * a + b - d - g + 15) % 30;
    int i = c / 4;
    int k = c % 4;
    int l = (32 + 2 * e + 2 * i - h - k) % 7;
    int m = (a + 11 * h + 22 * l) / 451;

    int mes = (h + l - 7 * m + 114) / 31;
    int dia = ((h + l - 7 * m + 114) % 31) + 1;

    return Fecha(dia, mes, y);
}

bool FeriadosEcuador::esNoMovible(const Fecha& f) {
    //Dias como el 1 de enero y 25 de diciemnre 
    return (f.getDia() == 1 && f.getMes() == 1) ||
           (f.getDia() == 25 && f.getMes() == 12);
}
Fecha FeriadosEcuador::aplicarTraslado(const Fecha& f) {
    if (esNoMovible(f))
        return f;
    switch (f.diaSemana()) {
        case 2: return f.restarDias(1); // martes    - lunes anterior
        case 3: return f.sumarDias(2);  // miércoles -  viernes siguiente
        case 4: return f.sumarDias(1);  // jueves    - viernes siguiente
        case 6: return f.restarDias(1); // sábado    - viernes anterior 
        case 0: return f.sumarDias(1);  // domingo   - lunes siguiente
        default: return f;              // lunes y viernes no cambian
    }
}

void FeriadosEcuador::obtener(int anio, ListaDoble<FeriadoInfo>& lista) {
    ListaDoble<FeriadoInfo> pendientes;
    auto fijo = [&](const Fecha& f, const char* nombre) {
        pendientes.insertar({f, nombre, f});
    };
    auto trasladable = [&](const Fecha& f, const char* nombre) {
        pendientes.insertar({aplicarTraslado(f), nombre, f});
    };

    // No trasladables
    fijo(Fecha(1, 1, anio), "Año Nuevo");
    fijo(Fecha(25, 12, anio), "Navidad");

    Fecha p = pascua(anio);
    fijo(p.restarDias(48), "Carnaval (lunes)");
    fijo(p.restarDias(47), "Carnaval (martes)");
    fijo(p.restarDias(2), "Viernes Santo");

    // Trasladables individuales
    trasladable(Fecha(1, 5, anio), "Día del Trabajo");
    trasladable(Fecha(24, 5, anio), "Batalla de Pichincha");
    trasladable(Fecha(10, 8, anio), "Primer Grito de Independencia");
    trasladable(Fecha(9, 10, anio), "Independencia de Guayaquil");

    // 2 y 3 de noviembre: son consecutivos y tienen reglas propias
    Fecha f2(2, 11, anio), f3(3, 11, anio);
    Fecha t2 = f2, t3 = f3;
    switch (f2.diaSemana()) {
        case 2: t3 = f3.restarDias(2); break;                        // mar+mié: mié -> lunes
        case 3: t2 = f2.sumarDias(2); break;                         // mié+jue: mié -> viernes
        case 5: t3 = f3.restarDias(2); break;                        // vie+sáb: sáb -> jueves
        case 6: t2 = f2.restarDias(1); t3 = f3.sumarDias(1); break;  // sáb+dom
        case 0: t2 = f2.sumarDias(2); break;                         // dom+lun: dom -> martes
        default: break;                                              // lun+mar y jue+vie
    }
    pendientes.insertar({t2, "Día de los Difuntos", f2});
    pendientes.insertar({t3, "Independencia de Cuenca", f3});

    
    if (anio == 2026) {
        fijo(Fecha(20, 11, 2026), "Suspensión nacional de la jornada (extraordinaria)");
    }

    // Se pasa a la lista de salida en orden de fecha.
    lista.vaciar();
    while (!pendientes.estaVacia()) {
        FeriadoInfo menor = pendientes.getCabeza()->getDato();
        pendientes.mostrar([&](FeriadoInfo x) {
            if (x < menor) {
                menor = x;
            }
        });
        lista.insertar(menor);
        pendientes.eliminar([&](FeriadoInfo x) {
            return x.fecha == menor.fecha && x.nombre == menor.nombre;
        });
    }
}

bool FeriadosEcuador::esFeriado(const Fecha& f) {
    ListaDoble<FeriadoInfo> lista;
    obtener(f.getAnio(), lista);
    return lista.buscar([&](FeriadoInfo x) { return x.fecha == f; }) != nullptr;
}
