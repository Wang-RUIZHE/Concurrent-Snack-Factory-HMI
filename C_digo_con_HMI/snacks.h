#ifndef SNACKS_H
#define SNACKS_H

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>

// Capacidad de cada estacion
#define CAPACIDAD 10

// Periodos de produccion (ms)
#define timeM 1000
#define timeT 1500

// Tiempos minimos de permanencia (ms)
#define time_Extrusion_M 2000
#define time_Extrusion_T 3000
#define time_Fritura 2000
#define time_Sazon 1000
#define time_Calidad_G 1500
#define time_Calidad_P 2000
#define time_Calidad_S 1500

extern struct timespec tiempo_PRST;

// Tipos de snacks
typedef enum {
    MAIZ_SUAVE,
    MAIZ_PICANTE,
    TRIGO_SUAVE
} TipoSnack;

// Estructura de un snack
typedef struct {
    int id;
    TipoSnack tipo;
    struct timespec tiempo_entrada;
} Snack;

// Buffer circular
typedef struct {
    Snack datos[CAPACIDAD];
    int entrada;
    int salida;
    int count;
    int estacion;

    pthread_mutex_t mutex;
    pthread_cond_t no_lleno;
    pthread_cond_t no_vacio;
} BufferCircular;

// Estaciones de la fabrica
typedef struct {
    BufferCircular extrusion_maiz;
    BufferCircular extrusion_trigo;
    BufferCircular fritura;
    BufferCircular sazonado_picante;
    BufferCircular sazonado_suave;
    BufferCircular calidad_geometrica;
    BufferCircular calidad_picante;
    BufferCircular calidad_suave;
} Fabrica;

// Funciones generales
void inicializarBuffer(BufferCircular *buffer);
void inicializarFabrica(Fabrica *fabrica);

long tiempoActual(void);
long tiempoTranscurrido(struct timespec inicio);
void esperarMs(long ms);

// Operaciones del buffer
void insertarSnack(BufferCircular *buffer, Snack snack);

Snack extraerSnack(BufferCircular *buffer,
                   long tiempo_minimo);

Snack extraerTipo(BufferCircular *buffer,
                  long tiempo_minimo,
                  TipoSnack tipo);

// Visualizacion
void listarBuffer(BufferCircular *buffer,
                  const char *nombre);

void listarFabrica(Fabrica *fabrica);

// Hilos productores
void *ThProdM(void *arg);
void *ThProdT(void *arg);

// Hilos de fritura
void *ThFritM(void *arg);
void *ThFritT(void *arg);

// Hilos de sazonado
void *ThSazonP(void *arg);
void *ThSazonS(void *arg);

// Hilos de calidad
void *ThCalidadG(void *arg);
void *ThCalidadPS(void *arg);

// Hilos consumidores finales
void *ThReady_MP(void *arg);
void *ThReady_MS(void *arg);
void *ThReady_T(void *arg);


typedef struct {
    long ultimo;
    long intervalo;
    double suma;
    unsigned long muestras;
    unsigned long anticipados;
} PeriodoProduccion;

typedef struct {
    unsigned long producidos;
    unsigned long finalizados;
    long transito;
    unsigned long tipos[3];
    PeriodoProduccion periodos[2];
} Estadisticas;

void leerEstadisticas(Estadisticas *datos);

#endif

