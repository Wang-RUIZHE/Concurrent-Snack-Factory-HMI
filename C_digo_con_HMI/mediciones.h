#ifndef MEDICIONES_H
#define MEDICIONES_H

#include <SDL2/SDL.h>

typedef struct {
    unsigned long muestras;
    unsigned long errores;
    long minimo;
    long maximo;
    double suma;
} MedicionTiempo;

void registrarTiempo(int estacion, long tiempo);
void leerTiempos(MedicionTiempo datos[8]);
void dibujarTiempos(SDL_Renderer *r);

#endif
