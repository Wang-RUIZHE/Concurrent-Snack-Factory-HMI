#ifndef CONEXION_H
#define CONEXION_H

#include "snacks.h"

int iniciarProduccion(void);
void leerEstaciones(int cantidades[8]);
long tiempoOperacion(void);

void leerConservacion(
    Estadisticas *datos,
    int *enEstaciones
);

#endif
