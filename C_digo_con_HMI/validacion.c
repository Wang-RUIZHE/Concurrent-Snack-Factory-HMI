#include "validacion.h"
#include "texto.h"
#include "snacks.h"
#include <stdio.h>

#define MUESTRAS 60

static int historial[8][MUESTRAS];
static int posicion = 0;
static int registros = 0;

static unsigned long muestras = 0;
static unsigned long errores = 0;
static int maximo = 0;

static Uint32 ultima = 0;

static SDL_Color blanco = {240,245,255,255};
static SDL_Color gris = {148,163,184,255};
static SDL_Color verde = {34,197,94,255};
static SDL_Color rojo = {239,68,68,255};
static SDL_Color amarillo = {250,204,21,255};

static SDL_Color colores[8] = {
    {59,130,246,255},
    {34,197,94,255},
    {250,204,21,255},
    {249,115,22,255},
    {168,85,247,255},
    {6,182,212,255},
    {236,72,153,255},
    {226,232,240,255}
};

static const char *nombres[8] = {
    "Extrusión maíz",
    "Extrusión trigo",
    "Fritura común",
    "Sazonado picante",
    "Sazonado suave",
    "Calidad geom.",
    "Calidad picante",
    "Calidad suave"
};

static void caja(SDL_Renderer *r,
                 int x, int y, int w, int h,
                 SDL_Color c)
{
    SDL_Rect a = {x,y,w,h};

    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255);
    SDL_RenderFillRect(r,&a);
}

static void linea(SDL_Renderer *r,
                  int x1,int y1,int x2,int y2,
                  SDL_Color c)
{
    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255);
    SDL_RenderDrawLine(r,x1,y1,x2,y2);
}

void registrarMuestra(const int cantidades[8])
{
    Uint32 ahora = SDL_GetTicks();

    if (muestras > 0 && ahora - ultima < 1000)
        return;

    ultima = ahora;

    for (int i = 0; i < 8; i++) {

        historial[i][posicion] = cantidades[i];

        if (cantidades[i] > maximo)
            maximo = cantidades[i];

        if (cantidades[i] < 0 ||
            cantidades[i] > CAPACIDAD)
            errores++;
    }

    posicion = (posicion + 1) % MUESTRAS;

    if (registros < MUESTRAS)
        registros++;

    muestras++;
}

void dibujarValidacion(SDL_Renderer *r)
{
    SDL_Color fondo = {30,41,59,255};
    SDL_Color panel = {15,23,42,255};
    SDL_Color rejilla = {51,65,85,255};

    char mensaje[128];

    caja(r,220,130,1040,590,fondo);

    texto(r,"VALIDACIÓN DE CAPACIDAD",
          245,145,27,blanco);

    texto(r,"Ocupación real de las ocho estaciones",
          245,185,17,gris);

    int x = 285;
    int y = 250;
    int w = 700;
    int h = 280;

    caja(r,x,y,w,h,panel);

    // Escala vertical: 0 a CAPACIDAD + 2
    for (int i = 0; i <= CAPACIDAD+2; i+=2) {

        int py = y+h-i*h/(CAPACIDAD+2);

        linea(r,x,py,x+w,py,rejilla);

        snprintf(mensaje,sizeof(mensaje),"%d",i);
        texto(r,mensaje,x-30,py-10,13,gris);
    }

    // Límite máximo permitido
    int limite = y+h-CAPACIDAD*h/(CAPACIDAD+2);

    linea(r,x,limite,x+w,limite,rojo);
    linea(r,x,limite+1,x+w,limite+1,rojo);

    texto(r,"Límite máximo",x+10,limite-22,13,rojo);

    // Curvas de las ocho estaciones
    int inicio =
        (posicion-registros+MUESTRAS)%MUESTRAS;

    for (int e = 0; e < 8; e++) {

        for (int j = 0; j < registros; j++) {

            int a = (inicio+j)%MUESTRAS;

            int px = x+j*w/(MUESTRAS-1);

            int valor = historial[e][a];
            if (valor < 0) valor = 0;
            if (valor > CAPACIDAD+2)
                valor = CAPACIDAD+2;

            int py = y+h-valor*h/(CAPACIDAD+2);

            caja(r,px-2,py-2,4,4,colores[e]);

            if (j > 0) {

                int b = (inicio+j-1)%MUESTRAS;
                int anterior = historial[e][b];

                if (anterior < 0) anterior = 0;
                if (anterior > CAPACIDAD+2)
                    anterior = CAPACIDAD+2;

                int px1 = x+(j-1)*w/(MUESTRAS-1);
                int py1 = y+h-anterior*h/(CAPACIDAD+2);

                linea(r,px1,py1,px,py,colores[e]);
            }
        }
    }

    texto(r,"Historial: hasta 60 muestras",
          285,540,14,gris);

    // Leyenda
    for (int i = 0; i < 8; i++) {

        int ly = 250+i*34;

        caja(r,1010,ly+5,12,12,colores[i]);

        texto(r,nombres[i],
              1030,ly,13,blanco);
    }

    // Criterios de aceptación
    caja(r,245,575,990,125,panel);

    snprintf(mensaje,sizeof(mensaje),
             "Criterio: 0 <= ocupación <= %d",
             CAPACIDAD);

    texto(r,mensaje,265,585,18,blanco);

    snprintf(mensaje,sizeof(mensaje),
             "Máximo registrado: %d / %d",
             maximo,CAPACIDAD);

    texto(r,mensaje,265,620,16,gris);

    snprintf(mensaje,sizeof(mensaje),
             "Comprobaciones: %lu",
             muestras*8);

    texto(r,mensaje,265,655,16,gris);

    snprintf(mensaje,sizeof(mensaje),
             "Infracciones: %lu",errores);

    texto(r,mensaje,820,585,17,
          errores ? rojo : blanco);

    if (errores > 0)
        texto(r,"INCORRECTO",820,635,23,rojo);
    else if (muestras < 10)
        texto(r,"EN CURSO",820,635,23,amarillo);
    else
        texto(r,"SIN INFRACCIONES",820,635,23,verde);
}
