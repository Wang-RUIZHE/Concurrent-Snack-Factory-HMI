#include "mediciones.h"
#include "snacks.h"
#include "texto.h"
#include <stdio.h>

static pthread_mutex_t mutex_mediciones =
    PTHREAD_MUTEX_INITIALIZER;

static MedicionTiempo mediciones[8] = {0};

static const long requisitos[8] = {
    2000, 3000, 2000, 1000,
    1000, 1500, 2000, 1500
};

static const char *nombres[8] = {
    "EX-01", "EX-02", "FR-01", "SZ-01",
    "SZ-02", "CG-01", "CP-01", "CS-01"
};

static SDL_Color blanco = {240,245,255,255};
static SDL_Color gris = {148,163,184,255};
static SDL_Color verde = {34,197,94,255};
static SDL_Color rojo = {239,68,68,255};
static SDL_Color azul = {59,130,246,255};
static SDL_Color amarillo = {250,204,21,255};

void registrarTiempo(int estacion, long tiempo)
{
    if (estacion < 0 || estacion >= 8)
        return;

    pthread_mutex_lock(&mutex_mediciones);

    MedicionTiempo *m = &mediciones[estacion];

    if (m->muestras == 0 || tiempo < m->minimo)
        m->minimo = tiempo;

    if (tiempo > m->maximo)
        m->maximo = tiempo;

    m->muestras++;
    m->suma += tiempo;

    if (tiempo < requisitos[estacion])
        m->errores++;

    pthread_mutex_unlock(&mutex_mediciones);
}

void leerTiempos(MedicionTiempo datos[8])
{
    pthread_mutex_lock(&mutex_mediciones);

    for (int i = 0; i < 8; i++)
        datos[i] = mediciones[i];

    pthread_mutex_unlock(&mutex_mediciones);
}

static void caja(SDL_Renderer *r,
                 int x,int y,int w,int h,
                 SDL_Color c)
{
    SDL_Rect a = {x,y,w,h};
    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255);
    SDL_RenderFillRect(r,&a);
}

void dibujarTiempos(SDL_Renderer *r)
{
    MedicionTiempo datos[8];
    leerTiempos(datos);

    SDL_Color fondo = {30,41,59,255};
    SDL_Color panel = {15,23,42,255};
    SDL_Color rejilla = {51,65,85,255};

    char mensaje[128];

    unsigned long total = 0;
    unsigned long errores = 0;
    int cobertura = 0;
    long escala = 4000;

    for (int i = 0; i < 8; i++) {
        total += datos[i].muestras;
        errores += datos[i].errores;

        if (datos[i].muestras > 0) {
            cobertura++;

            if (datos[i].minimo > escala)
                escala = datos[i].minimo;
        }
    }

    escala = ((escala + 999) / 1000) * 1000;

    caja(r,220,130,1040,590,fondo);

    texto(r,"VALIDACIÓN DE TIEMPOS",
          245,145,27,blanco);

    texto(r,"Tiempo mínimo exigido y registrado",
          245,185,17,gris);

    caja(r,285,250,930,280,panel);

    // Eje vertical
    for (int i = 0; i <= 4; i++) {

        int py = 530-i*70;

        caja(r,285,py,930,1,rejilla);

        snprintf(mensaje,sizeof(mensaje),
                 "%ld",escala*i/4);

        texto(r,mensaje,230,py-8,12,gris);
    }

    // Barras de las ocho estaciones
    for (int i = 0; i < 8; i++) {

        int x = 305+i*112;

        int h1 = (int)(requisitos[i]*280.0/escala);

        caja(r,x,530-h1,30,h1,azul);

        snprintf(mensaje,sizeof(mensaje),
                 "%ld",requisitos[i]);

        texto(r,mensaje,x-2,510-h1,12,azul);

        if (datos[i].muestras > 0) {

            int h2 = (int)(datos[i].minimo*280.0/escala);

            SDL_Color color =
                datos[i].errores ? rojo : verde;

            caja(r,x+35,530-h2,30,h2,color);

            snprintf(mensaje,sizeof(mensaje),
                     "%ld",datos[i].minimo);

            texto(r,mensaje,x+33,510-h2,12,color);

        } else {
            texto(r,"--",x+40,505,13,gris);
        }

        texto(r,nombres[i],x+8,540,14,blanco);
    }

    caja(r,290,565,12,12,azul);
    texto(r,"Tiempo exigido",310,562,14,gris);

    caja(r,500,565,12,12,verde);
    texto(r,"Mínimo registrado",520,562,14,gris);

    caja(r,780,565,12,12,rojo);
    texto(r,"Infracción",800,562,14,gris);

    // Resultados
    caja(r,245,590,990,110,panel);

    texto(r,"Criterio: T real >= T mínimo",
          265,600,18,blanco);

    snprintf(mensaje,sizeof(mensaje),
             "Productos comprobados: %lu",total);

    texto(r,mensaje,265,635,16,gris);

    snprintf(mensaje,sizeof(mensaje),
             "Estaciones comprobadas: %d / 8",
             cobertura);

    texto(r,mensaje,265,665,16,gris);

    snprintf(mensaje,sizeof(mensaje),
             "Infracciones: %lu",errores);

    texto(r,mensaje,820,605,17,
          errores ? rojo : blanco);

    if (errores > 0)
        texto(r,"INCORRECTO",820,650,23,rojo);
    else if (cobertura < 8)
        texto(r,"EN CURSO",820,650,23,amarillo);
    else
        texto(r,"SIN INFRACCIONES",820,650,23,verde);
}
