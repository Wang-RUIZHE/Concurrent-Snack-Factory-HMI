#ifndef FIFO_H
#define FIFO_H

#include "snacks.h"
#include <SDL2/SDL.h>

void registrarEntradaFIFO(int estacion, Snack snack);
void registrarSalidaFIFO(int estacion, Snack snack);
void dibujarFIFO(SDL_Renderer *r);

#endif
