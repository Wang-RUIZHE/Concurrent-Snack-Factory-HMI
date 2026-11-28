#include "fifo.h"
#include "texto.h"

typedef struct {
    Snack cola[CAPACIDAD];
    int cantidad;
    int ultimaEntrada;
    int ultimaSalida;
    unsigned long entradas;
    unsigned long comprobaciones;
    unsigned long errores;
} EstadoFIFO;

static EstadoFIFO estados[8];

static pthread_mutex_t mutex_fifo =
    PTHREAD_MUTEX_INITIALIZER;

static SDL_Color blanco = {240,245,255,255};
static SDL_Color gris = {148,163,184,255};
static SDL_Color verde = {34,197,94,255};
static SDL_Color rojo = {239,68,68,255};
static SDL_Color amarillo = {250,204,21,255};
static SDL_Color azul = {59,130,246,255};
static SDL_Color fondo = {30,41,59,255};
static SDL_Color panel = {15,23,42,255};
static SDL_Color vacio = {51,65,85,255};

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

void registrarEntradaFIFO(int estacion, Snack snack)
{
    if (estacion < 0 || estacion >= 8)
        return;

    pthread_mutex_lock(&mutex_fifo);

    EstadoFIFO *e = &estados[estacion];

    e->entradas++;
    e->ultimaEntrada = snack.id;

    if (e->cantidad >= CAPACIDAD) {
        e->errores++;
    } else {
        e->cola[e->cantidad++] = snack;
    }

    pthread_mutex_unlock(&mutex_fifo);
}

void registrarSalidaFIFO(int estacion, Snack snack)
{
    if (estacion < 0 || estacion >= 8)
        return;

    pthread_mutex_lock(&mutex_fifo);

    EstadoFIFO *e = &estados[estacion];

    e->comprobaciones++;
    e->ultimaSalida = snack.id;

    if (e->cantidad == 0) {
        e->errores++;
    } else {
        if (e->cola[0].id != snack.id ||
            e->cola[0].tipo != snack.tipo)
            e->errores++;

        for (int i = 1; i < e->cantidad; i++)
            e->cola[i-1] = e->cola[i];

        e->cantidad--;
    }

    pthread_mutex_unlock(&mutex_fifo);
}

static void caja(SDL_Renderer *r,
                 int x,int y,int w,int h,
                 SDL_Color c)
{
    SDL_Rect a = {x,y,w,h};

    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255);
    SDL_RenderFillRect(r,&a);
}

static SDL_Color colorProducto(TipoSnack tipo)
{
    if (tipo == MAIZ_SUAVE)
        return amarillo;

    if (tipo == MAIZ_PICANTE)
        return rojo;

    return azul;
}

void dibujarFIFO(SDL_Renderer *r)
{
    EstadoFIFO datos[8];

    pthread_mutex_lock(&mutex_fifo);

    for (int i = 0; i < 8; i++)
        datos[i] = estados[i];

    pthread_mutex_unlock(&mutex_fifo);

    char mensaje[128];

    unsigned long total = 0;
    unsigned long errores = 0;
    int cobertura = 0;

    caja(r,220,130,1040,590,fondo);

    texto(r,"VALIDACIÓN FIFO",
          245,145,27,blanco);

    texto(r,"Orden real de entrada y salida",
          245,185,17,gris);

    texto(r,"Estación",245,225,15,gris);
    texto(r,"Salida / Primero",440,225,15,gris);
    texto(r,"Entrada / Último",920,225,15,gris);

    for (int i = 0; i < 8; i++) {

        int y = 255+i*38;

        texto(r,nombres[i],245,y+7,15,blanco);

        for (int j = 0; j < CAPACIDAD; j++) {

            int x = 440+j*59;

            caja(r,x,y,55,32,vacio);

            if (j < datos[i].cantidad) {

                Snack snack = datos[i].cola[j];

                SDL_Color color =
                    colorProducto(snack.tipo);

                caja(r,x,y,55,32,color);

                snprintf(mensaje,sizeof(mensaje),
                         "%d",snack.id);

                texto(r,mensaje,x+3,y+8,12,panel);
            }
        }

        snprintf(mensaje,sizeof(mensaje),
                 "%d/10",datos[i].cantidad);

        texto(r,mensaje,1050,y+7,14,gris);

        if (datos[i].errores > 0)
            texto(r,"ERROR",1120,y+7,14,rojo);
        else if (datos[i].comprobaciones > 0)
            texto(r,"OK",1120,y+7,14,verde);
        else
            texto(r,"--",1120,y+7,14,gris);

        total += datos[i].comprobaciones;
        errores += datos[i].errores;

        if (datos[i].comprobaciones > 0)
            cobertura++;
    }

    caja(r,250,570,12,12,amarillo);
    texto(r,"Maíz suave",270,567,14,gris);

    caja(r,450,570,12,12,rojo);
    texto(r,"Maíz picante",470,567,14,gris);

    caja(r,680,570,12,12,azul);
    texto(r,"Trigo suave",700,567,14,gris);

    caja(r,245,600,990,100,panel);

    texto(r,"Criterio: primero en entrar, primero en salir",
          265,610,17,blanco);

    snprintf(mensaje,sizeof(mensaje),
             "Comprobaciones: %lu",total);

    texto(r,mensaje,265,645,16,gris);

    snprintf(mensaje,sizeof(mensaje),
             "Estaciones: %d / 8",cobertura);

    texto(r,mensaje,265,675,16,gris);

    snprintf(mensaje,sizeof(mensaje),
             "Infracciones: %lu",errores);

    texto(r,mensaje,820,615,17,
          errores ? rojo : blanco);

    if (errores > 0)
        texto(r,"INCORRECTO",820,655,23,rojo);
    else if (cobertura < 8)
        texto(r,"EN CURSO",820,655,23,amarillo);
    else
        texto(r,"SIN INFRACCIONES",820,655,23,verde);
}
