#ifndef TEXTO_H
#define TEXTO_H

#include <SDL2/SDL.h>

int iniciarTexto(void);
void cerrarTexto(void);

void texto(SDL_Renderer *r, const char *cadena,
           int x, int y, int size, SDL_Color color);

#endif
