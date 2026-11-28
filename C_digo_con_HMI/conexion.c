#include "conexion.h"

static Fabrica fabrica;
static pthread_t hilos[11];

int iniciarProduccion(void)
{
    inicializarFabrica(&fabrica);

    void *(*funciones[11])(void *) = {
        ThProdM,
        ThProdT,
        ThFritM,
        ThFritT,
        ThSazonP,
        ThSazonS,
        ThCalidadG,
        ThCalidadPS,
        ThReady_MP,
        ThReady_MS,
        ThReady_T
    };

    for (int i = 0; i < 11; i++) {
        int error = pthread_create(
            &hilos[i], NULL,
            funciones[i], &fabrica
        );

        if (error != 0) {
            fprintf(stderr,
                "Error al crear el hilo %d\n", i);
            return -1;
        }
    }

    return 0;
}

void leerEstaciones(int cantidades[8])
{
    BufferCircular *estaciones[8] = {
        &fabrica.extrusion_maiz,
        &fabrica.extrusion_trigo,
        &fabrica.fritura,
        &fabrica.sazonado_picante,
        &fabrica.sazonado_suave,
        &fabrica.calidad_geometrica,
        &fabrica.calidad_picante,
        &fabrica.calidad_suave
    };

    for (int i = 0; i < 8; i++)
        pthread_mutex_lock(&estaciones[i]->mutex);

    for (int i = 0; i < 8; i++)
        cantidades[i] = estaciones[i]->count;

    for (int i = 7; i >= 0; i--)
        pthread_mutex_unlock(&estaciones[i]->mutex);
}

long tiempoOperacion(void)
{
    return tiempoTranscurrido(tiempo_PRST);
}


void leerConservacion(
    Estadisticas *datos,
    int *enEstaciones)
{
    BufferCircular *estaciones[8] = {
        &fabrica.extrusion_maiz,
        &fabrica.extrusion_trigo,
        &fabrica.fritura,
        &fabrica.sazonado_picante,
        &fabrica.sazonado_suave,
        &fabrica.calidad_geometrica,
        &fabrica.calidad_picante,
        &fabrica.calidad_suave
    };

    for (int i = 0; i < 8; i++)
        pthread_mutex_lock(&estaciones[i]->mutex);

    *enEstaciones = 0;

    for (int i = 0; i < 8; i++)
        *enEstaciones += estaciones[i]->count;

    leerEstadisticas(datos);

    for (int i = 7; i >= 0; i--)
        pthread_mutex_unlock(&estaciones[i]->mutex);
}
