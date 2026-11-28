#include "conservacion.h"
#include "conexion.h"
#include "texto.h"

#define HISTORIAL 60

static long generados[HISTORIAL];
static long contabilizados[HISTORIAL];

static int muestras = 0;

static unsigned long comprobaciones = 0;
static unsigned long errores = 0;

static Estadisticas datos;
static int estaciones = 0;
static long diferencia = 0;

static Uint32 ultimaMuestra = 0;

static SDL_Color blanco = {240,245,255,255};
static SDL_Color gris = {148,163,184,255};
static SDL_Color verde = {34,197,94,255};
static SDL_Color rojo = {239,68,68,255};
static SDL_Color azul = {59,130,246,255};
static SDL_Color amarillo = {250,204,21,255};
static SDL_Color fondo = {30,41,59,255};
static SDL_Color panel = {15,23,42,255};
static SDL_Color rejilla = {51,65,85,255};

void registrarConservacion(void)
{
    Uint32 ahora = SDL_GetTicks();

    if (comprobaciones > 0 &&
        ahora - ultimaMuestra < 1000)
        return;

    ultimaMuestra = ahora;

    leerConservacion(&datos, &estaciones);

    long total = (long)datos.finalizados
                 + estaciones
                 + datos.transito;

    diferencia = (long)datos.producidos - total;

    comprobaciones++;

    if (diferencia != 0 || datos.transito < 0)
        errores++;

    if (muestras == HISTORIAL) {

        for (int i = 1; i < HISTORIAL; i++) {
            generados[i-1] = generados[i];
            contabilizados[i-1] = contabilizados[i];
        }

        muestras--;
    }

    generados[muestras] = (long)datos.producidos;
    contabilizados[muestras] = total;

    muestras++;
}

static void caja(SDL_Renderer *r,
                 int x,int y,int w,int h,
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


void dibujarConservacion(SDL_Renderer *r)
{
    char mensaje[128];

    caja(r,220,130,1040,590,fondo);

    texto(r,"VALIDACIÓN DE LA PRODUCCIÓN",
          245,145,25,blanco);

    texto(r,"Balance de materiales y periodos de producción",
          245,185,16,gris);

    // 1. Conservacion de productos

    caja(r,245,220,680,280,panel);

    texto(r,"CONSERVACIÓN DE PRODUCTOS",
          265,230,18,blanco);

    long escala = 20;

    for (int i = 0; i < muestras; i++) {
        if (generados[i] > escala)
            escala = generados[i];

        if (contabilizados[i] > escala)
            escala = contabilizados[i];
    }

    escala = ((escala+19)/20)*20;

    for (int i = 0; i <= 4; i++) {

        int y = 440-i*42;

        linea(r,300,y,900,y,rejilla);

        snprintf(mensaje,sizeof(mensaje),
                 "%ld",escala*i/4);

        texto(r,mensaje,255,y-7,12,gris);
    }

    for (int i = 1; i < muestras; i++) {

        int x1 = 300+(i-1)*600/(HISTORIAL-1);
        int x2 = 300+i*600/(HISTORIAL-1);

        int y1 = 440-generados[i-1]*168.0/escala;
        int y2 = 440-generados[i]*168.0/escala;

        linea(r,x1,y1-1,x2,y2-1,azul);
        linea(r,x1,y1,x2,y2,azul);
        linea(r,x1,y1+1,x2,y2+1,azul);

        y1 = 440-contabilizados[i-1]*168.0/escala;
        y2 = 440-contabilizados[i]*168.0/escala;

        linea(r,x1,y1,x2,y2,verde);
    }

    caja(r,270,460,12,12,azul);
    texto(r,"Generados",290,457,13,gris);

    caja(r,430,460,12,12,verde);
    texto(r,"Contabilizados",450,457,13,gris);

    snprintf(mensaje,sizeof(mensaje),
             "Diferencia: %ld",diferencia);

    texto(r,mensaje,690,455,17,
          diferencia ? rojo : verde);

    // 2. Contadores y distribucion

    caja(r,940,220,295,390,panel);

    texto(r,"BALANCE DE MATERIALES",
          955,230,16,blanco);

    snprintf(mensaje,sizeof(mensaje),
             "Generados: %lu",datos.producidos);

    texto(r,mensaje,955,265,17,azul);

    snprintf(mensaje,sizeof(mensaje),
             "Finalizados: %lu",datos.finalizados);

    texto(r,mensaje,955,295,17,verde);

    snprintf(mensaje,sizeof(mensaje),
             "En estaciones: %d",estaciones);

    texto(r,mensaje,955,325,17,blanco);

    snprintf(mensaje,sizeof(mensaje),
             "En tránsito: %ld",datos.transito);

    texto(r,mensaje,955,355,17,amarillo);

    linea(r,955,390,1220,390,rejilla);

    texto(r,"DISTRIBUCIÓN DE PRODUCTOS",
          955,405,15,blanco);

    const char *tipos[3] = {
        "Maíz suave",
        "Maíz picante",
        "Trigo suave"
    };

    SDL_Color colores[3] = {
        amarillo, rojo, azul
    };

    for (int i = 0; i < 3; i++) {

        int y = 440+i*50;

        double porcentaje = datos.producidos
            ? 100.0*datos.tipos[i]/datos.producidos
            : 0.0;

        snprintf(mensaje,sizeof(mensaje),
                 "%s: %lu (%.1f%%)",
                 tipos[i],datos.tipos[i],porcentaje);

        texto(r,mensaje,955,y,14,blanco);

        caja(r,955,y+22,250,10,rejilla);

        caja(r,955,y+22,
             (int)(250*porcentaje/100.0),
             10,colores[i]);
    }

    // 3. Periodos de produccion

    caja(r,245,510,680,100,panel);

    texto(r,"PERIODOS DE PRODUCCIÓN",
          265,520,17,blanco);

    texto(r,"Objetivo",425,545,13,gris);
    texto(r,"Último",570,545,13,gris);
    texto(r,"Media",730,545,13,gris);

    const char *cultivos[2] = {"Maíz","Trigo"};

    long objetivos[2] = {timeM,timeT};

    for (int i = 0; i < 2; i++) {

        int y = 565+i*22;

        PeriodoProduccion *p = &datos.periodos[i];

        texto(r,cultivos[i],265,y,15,
              i == 0 ? amarillo : azul);

        snprintf(mensaje,sizeof(mensaje),
                 "%ld ms",objetivos[i]);

        texto(r,mensaje,425,y,14,blanco);

        if (p->muestras > 0) {

            snprintf(mensaje,sizeof(mensaje),
                     "%ld ms",p->intervalo);

            texto(r,mensaje,570,y,14,blanco);

            snprintf(mensaje,sizeof(mensaje),
                     "%.1f ms",p->suma/p->muestras);

            texto(r,mensaje,730,y,14,blanco);

        } else {

            texto(r,"--",570,y,14,gris);
            texto(r,"--",730,y,14,gris);
        }
    }

    // 4. Resultados

    caja(r,245,625,990,80,panel);

    snprintf(mensaje,sizeof(mensaje),
             "Conservación: %lu comprobaciones | %lu infracciones",
             comprobaciones,errores);

    texto(r,mensaje,265,635,15,blanco);

    if (errores > 0)
        texto(r,"INCORRECTO",1030,635,15,rojo);
    else if (comprobaciones >= 10 &&
             datos.finalizados > 0)
        texto(r,"SIN INFRACCIONES",1030,635,15,verde);
    else
        texto(r,"EN CURSO",1030,635,15,amarillo);

    unsigned long anticipados =
        datos.periodos[0].anticipados +
        datos.periodos[1].anticipados;

    int relacion = (3L*timeM == 2L*timeT);

    snprintf(mensaje,sizeof(mensaje),
             "Periodos 2:3 | Intervalos anticipados: %lu",
             anticipados);

    texto(r,mensaje,265,665,15,blanco);

    if (!relacion || anticipados > 0)
        texto(r,"REVISAR",1030,665,15,rojo);
    else if (datos.periodos[0].muestras < 5 ||
             datos.periodos[1].muestras < 5)
        texto(r,"EN CURSO",1030,665,15,amarillo);
    else
        texto(r,"SIN ANTICIPOS",1030,665,15,verde);
}
