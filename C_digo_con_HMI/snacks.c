#include "fifo.h"
#include "mediciones.h"
#include "snacks.h"

// Variable global de tiempo
struct timespec tiempo_PRST;

static pthread_mutex_t mutex_stats =
    PTHREAD_MUTEX_INITIALIZER;

static Estadisticas stats = {0};

void leerEstadisticas(Estadisticas *datos)
{
    pthread_mutex_lock(&mutex_stats);
    *datos = stats;
    pthread_mutex_unlock(&mutex_stats);
}

static void registrarProduccion(TipoSnack tipo)
{
    pthread_mutex_lock(&mutex_stats);
    stats.producidos++;
    stats.tipos[tipo]++;

    int indice = (tipo == TRIGO_SUAVE) ? 1 : 0;
    long ahora = tiempoActual();
    long objetivo = indice == 0 ? timeM : timeT;

    PeriodoProduccion *p = &stats.periodos[indice];

    if (p->ultimo != 0) {
        p->intervalo = ahora - p->ultimo;
        p->suma += p->intervalo;
        p->muestras++;

        if (p->intervalo < objetivo)
            p->anticipados++;
    }

    p->ultimo = ahora;

    pthread_mutex_unlock(&mutex_stats);
}

static void registrarFinalizado(void)
{
    pthread_mutex_lock(&mutex_stats);

    stats.finalizados++;
    stats.transito--;

    pthread_mutex_unlock(&mutex_stats);
}

static void registrarTransito(int cambio)
{
    pthread_mutex_lock(&mutex_stats);

    stats.transito += cambio;

    pthread_mutex_unlock(&mutex_stats);
}



// ==================================================
// 1. INICIALIZACION
// ==================================================

// Inicializar un buffer circular
void inicializarBuffer(BufferCircular *buffer)
{
    buffer->entrada = 0;
    buffer->salida = 0;
    buffer->count = 0;
    buffer->estacion = -1;

    pthread_mutex_init(&buffer->mutex, NULL);

    pthread_cond_init(&buffer->no_lleno, NULL);
    pthread_cond_init(&buffer->no_vacio, NULL);
}

// Inicializar todas las estaciones
void inicializarFabrica(Fabrica *fabrica)
{
    inicializarBuffer(&fabrica->extrusion_maiz);
    fabrica->extrusion_maiz.estacion = 0;
    inicializarBuffer(&fabrica->extrusion_trigo);
    fabrica->extrusion_trigo.estacion = 1;
    inicializarBuffer(&fabrica->fritura);
    fabrica->fritura.estacion = 2;
    inicializarBuffer(&fabrica->sazonado_picante);
    fabrica->sazonado_picante.estacion = 3;
    inicializarBuffer(&fabrica->sazonado_suave);
    fabrica->sazonado_suave.estacion = 4;
    inicializarBuffer(&fabrica->calidad_geometrica);
    fabrica->calidad_geometrica.estacion = 5;
    inicializarBuffer(&fabrica->calidad_picante);
    fabrica->calidad_picante.estacion = 6;
    inicializarBuffer(&fabrica->calidad_suave);
    fabrica->calidad_suave.estacion = 7;

    clock_gettime(CLOCK_MONOTONIC, &tiempo_PRST);
}

// ==================================================
// 2. FUNCIONES DE TIEMPO
// ==================================================

// Tiempo actual en milisegundos
long tiempoActual(void)
{
    struct timespec ahora;

    clock_gettime(CLOCK_MONOTONIC, &ahora);

    return ahora.tv_sec * 1000L
           + ahora.tv_nsec / 1000000L;
}

// Tiempo transcurrido desde un instante
long tiempoTranscurrido(struct timespec inicio)
{
    struct timespec ahora;

    clock_gettime(CLOCK_MONOTONIC, &ahora);

    long segundos = ahora.tv_sec - inicio.tv_sec;
    long nanosegundos = ahora.tv_nsec - inicio.tv_nsec;

    if (nanosegundos < 0)
    {
        segundos--;
        nanosegundos += 1000000000L;
    }

    return segundos * 1000L
           + nanosegundos / 1000000L;
}

// Espera en milisegundos
void esperarMs(long ms)
{
    if (ms <= 0)
        return;

    struct timespec espera;

    espera.tv_sec = ms / 1000;
    espera.tv_nsec = (ms % 1000) * 1000000L;

    nanosleep(&espera, NULL);
}

// ==================================================
// 3. OPERACIONES DEL BUFFER CIRCULAR
// ==================================================

// Insertar un snack en el buffer
void insertarSnack(BufferCircular *buffer, Snack snack)
{
    pthread_mutex_lock(&buffer->mutex);

    while (buffer->count == CAPACIDAD)
    {
        pthread_cond_wait(
            &buffer->no_lleno,
            &buffer->mutex
        );
    }

    clock_gettime(
        CLOCK_MONOTONIC,
        &snack.tiempo_entrada
    );

    buffer->datos[buffer->entrada] = snack;

    buffer->entrada =
        (buffer->entrada + 1) % CAPACIDAD;

    buffer->count++;

    if (buffer->estacion == 0 ||
        buffer->estacion == 1)
        registrarProduccion(snack.tipo);
    else
        registrarTransito(-1);

    registrarEntradaFIFO(buffer->estacion, snack);

    pthread_cond_broadcast(&buffer->no_vacio);

    pthread_mutex_unlock(&buffer->mutex);
}

// Extraer un snack respetando el tiempo minimo

// Funcion generica de extraccion FIFO
static Snack extraerTipoModo(
    BufferCircular *buffer,
    long tiempo_minimo,
    TipoSnack tipo,
    int modo)
{
    Snack snack;
    long restante;
    int compatible;

    pthread_mutex_lock(&buffer->mutex);

    while (1)
    {
        // Esperar si el buffer esta vacio
        while (buffer->count == 0)
        {
            pthread_cond_wait(
                &buffer->no_vacio,
                &buffer->mutex
            );
        }

        // Consultar el primer elemento
        snack = buffer->datos[buffer->salida];

        // Comprobar el tipo de producto
        if (modo == 2)
        {
            compatible = 1;
        }
        else if (modo == 1 && tipo == MAIZ_SUAVE)
        {
            compatible =
                snack.tipo == MAIZ_SUAVE ||
                snack.tipo == TRIGO_SUAVE;
        }
        else
        {
            compatible = snack.tipo == tipo;
        }

        if (!compatible)
        {
            pthread_cond_wait(
                &buffer->no_vacio,
                &buffer->mutex
            );

            continue;
        }

        // Comprobar el tiempo minimo
        restante = tiempo_minimo -
            tiempoTranscurrido(snack.tiempo_entrada);

        if (restante > 0)
        {
            pthread_mutex_unlock(&buffer->mutex);

            esperarMs(restante);

            pthread_mutex_lock(&buffer->mutex);

            continue;
        }

        break;
    }

    // Extraccion FIFO
    buffer->salida =
        (buffer->salida + 1) % CAPACIDAD;

    buffer->count--;

    registrarTransito(1);

    registrarSalidaFIFO(buffer->estacion, snack);

    registrarTiempo(
        buffer->estacion,
        tiempoTranscurrido(snack.tiempo_entrada)
    );

    // Notificar a los hilos
    pthread_cond_signal(&buffer->no_lleno);
    pthread_cond_broadcast(&buffer->no_vacio);

    pthread_mutex_unlock(&buffer->mutex);

    return snack;
}

// Extraccion sin filtro
Snack extraerSnack(
    BufferCircular *buffer,
    long tiempo_minimo)
{
    return extraerTipoModo(
        buffer,
        tiempo_minimo,
        MAIZ_SUAVE,
        2
    );
}

// Extraccion segun el sabor
Snack extraerTipo(
    BufferCircular *buffer,
    long tiempo_minimo,
    TipoSnack tipo)
{
    return extraerTipoModo(
        buffer,
        tiempo_minimo,
        tipo,
        1
    );
}


// Extraer un snack si esta disponible
int intentarExtraer(BufferCircular *buffer,
                    long tiempo_minimo,
                    Snack *snack)
{
    pthread_mutex_lock(&buffer->mutex);

    if (buffer->count == 0)
    {
        pthread_mutex_unlock(&buffer->mutex);
        return 0;
    }

    *snack = buffer->datos[buffer->salida];

    if (tiempoTranscurrido(snack->tiempo_entrada)
        < tiempo_minimo)
    {
        pthread_mutex_unlock(&buffer->mutex);
        return 0;
    }

    buffer->salida =
        (buffer->salida + 1) % CAPACIDAD;

    buffer->count--;

    registrarTransito(1);

    registrarSalidaFIFO(buffer->estacion, *snack);

    registrarTiempo(
        buffer->estacion,
        tiempoTranscurrido(snack->tiempo_entrada)
    );

    pthread_cond_signal(&buffer->no_lleno);
    pthread_cond_broadcast(&buffer->no_vacio);

    pthread_mutex_unlock(&buffer->mutex);

    return 1;
}

// ==================================================
// 4. EXTRUSION
// ==================================================

// Hilo 1: Productor de maiz

// Funcion generica para los hilos productores
static void producirSnacks(
    BufferCircular *buffer,
    long periodo,
    int id_inicial,
    int es_maiz,
    const char *nombre_hilo,
    const char *nombre_producto)
{
    int id = id_inicial;
    unsigned int semilla =
        (unsigned int)time(NULL) ^ (unsigned int)id_inicial;

    if (es_maiz)
        printf("Semilla aleatoria: %u\n", semilla);


    while (1)
    {
        Snack snack;

        snack.id = id++;

        if (es_maiz)
        {
            snack.tipo = (rand_r(&semilla) % 2 == 0)
                         ? MAIZ_PICANTE
                         : MAIZ_SUAVE;
        }
        else
        {
            snack.tipo = TRIGO_SUAVE;
        }

        insertarSnack(buffer, snack);

        printf("[%s] Snack %s %d producido\n",
               nombre_hilo,
               nombre_producto,
               snack.id);

        esperarMs(periodo);
    }
}

void *ThProdM(void *arg)
{
    Fabrica *fabrica = (Fabrica *)arg;

    producirSnacks(
        &fabrica->extrusion_maiz,
        timeM,
        1,
        1,
        "ThProdM",
        "maiz"
    );

    return NULL;
}

// Hilo 2: Productor de trigo
void *ThProdT(void *arg)
{
    Fabrica *fabrica = (Fabrica *)arg;

    producirSnacks(
        &fabrica->extrusion_trigo,
        timeT,
        100001,
        0,
        "ThProdT",
        "trigo"
    );

    return NULL;
}

// ==================================================
// 5. FRITURA
// ==================================================

// Hilo 3: Fritura de maiz
static void transportarSnack(
    BufferCircular *origen,
    BufferCircular *destino,
    long tiempo_minimo,
    const char *nombre_hilo,
    const char *nombre_destino)
{
    Snack snack = extraerSnack(
        origen,
        tiempo_minimo
    );

    insertarSnack(destino, snack);

    printf("[%s] Snack %d entra en %s\n",
           nombre_hilo,
           snack.id,
           nombre_destino);
}

void *ThFritM(void *arg)
{
    Fabrica *fabrica = (Fabrica *)arg;

    while (1)
    {
        transportarSnack(
            &fabrica->extrusion_maiz,
            &fabrica->fritura,
            time_Extrusion_M,
            "ThFritM",
            "fritura"
        );
    }

    return NULL;
}

// Hilo 4: Fritura de trigo
void *ThFritT(void *arg)
{
    Fabrica *fabrica = (Fabrica *)arg;

    while (1)
    {
        transportarSnack(
            &fabrica->extrusion_trigo,
            &fabrica->fritura,
            time_Extrusion_T,
            "ThFritT",
            "fritura"
        );
    }

    return NULL;
}

// ==================================================
// 6. SAZONADO
// ==================================================

// Hilo 5: Sazonado picante

// Funcion generica para los hilos de sazonado
static void sazonarSnack(
    BufferCircular *origen,
    BufferCircular *destino,
    TipoSnack tipo,
    const char *nombre_hilo,
    const char *nombre_destino)
{
    Snack snack = extraerTipo(
        origen,
        time_Fritura,
        tipo
    );

    insertarSnack(destino, snack);

    printf("[%s] Snack %d entra en %s\n",
           nombre_hilo,
           snack.id,
           nombre_destino);
}

void *ThSazonP(void *arg)
{
    Fabrica *fabrica = (Fabrica *)arg;

    while (1)
    {
        sazonarSnack(
            &fabrica->fritura,
            &fabrica->sazonado_picante,
            MAIZ_PICANTE,
            "ThSazonP",
            "sazonado picante"
        );
    }

    return NULL;
}

// Hilo 6: Sazonado suave
void *ThSazonS(void *arg)
{
    Fabrica *fabrica = (Fabrica *)arg;

    while (1)
    {
        sazonarSnack(
            &fabrica->fritura,
            &fabrica->sazonado_suave,
            MAIZ_SUAVE,
            "ThSazonS",
            "sazonado suave"
        );
    }

    return NULL;
}

// ==================================================
// 7. CONTROL DE CALIDAD
// ==================================================

// Hilo 7: Control de calidad geometrica
void *ThCalidadG(void *arg)
{
    Fabrica *fabrica = (Fabrica *)arg;

    Snack snack;

    while (1)
    {
        int encontrado = 0;

        if (intentarExtraer(
                &fabrica->sazonado_picante,
                time_Sazon,
                &snack))
        {
            insertarSnack(
                &fabrica->calidad_geometrica,
                snack
            );

            printf(
                "[ThCalidadG] Snack %d entra en calidad geometrica\n",
                snack.id
            );

            encontrado = 1;
        }

        if (intentarExtraer(
                &fabrica->sazonado_suave,
                time_Sazon,
                &snack))
        {
            insertarSnack(
                &fabrica->calidad_geometrica,
                snack
            );

            printf(
                "[ThCalidadG] Snack %d entra en calidad geometrica\n",
                snack.id
            );

            encontrado = 1;
        }

        if (!encontrado)
            esperarMs(10);
    }

    return NULL;
}

// Hilo 8: Distribucion al control de sabor
void *ThCalidadPS(void *arg)
{
    Fabrica *fabrica = (Fabrica *)arg;

    while (1)
    {
        Snack snack = extraerSnack(
            &fabrica->calidad_geometrica,
            time_Calidad_G
        );

        if (snack.tipo == MAIZ_PICANTE)
        {
            insertarSnack(
                &fabrica->calidad_picante,
                snack
            );

            printf(
                "[ThCalidadPS] Snack %d entra en calidad picante\n",
                snack.id
            );
        }
        else
        {
            insertarSnack(
                &fabrica->calidad_suave,
                snack
            );

            printf(
                "[ThCalidadPS] Snack %d entra en calidad suave\n",
                snack.id
            );
        }
    }

    return NULL;
}

// ==================================================
// 8. PRODUCTOS FINALIZADOS
// ==================================================

// Hilo 9: Producto final de maiz picante

// Funcion generica para finalizar productos
static void finalizarSnack(
    BufferCircular *buffer,
    long tiempo_minimo,
    TipoSnack tipo,
    const char *nombre_hilo,
    const char *nombre_tipo)
{
    Snack snack = extraerTipoModo(
        buffer,
        tiempo_minimo,
        tipo,
        0
    );

    registrarFinalizado();

    printf("[%s] Snack %d FINALIZADO: %s\n",
           nombre_hilo,
           snack.id,
           nombre_tipo);
}

void *ThReady_MP(void *arg)
{
    Fabrica *fabrica = (Fabrica *)arg;

    while (1)
    {
        finalizarSnack(
            &fabrica->calidad_picante,
            time_Calidad_P,
            MAIZ_PICANTE,
            "ThReady_MP",
            "MAIZ PICANTE"
        );
    }

    return NULL;
}

// Hilo 10: Producto final de maiz suave
void *ThReady_MS(void *arg)
{
    Fabrica *fabrica = (Fabrica *)arg;

    while (1)
    {
        finalizarSnack(
            &fabrica->calidad_suave,
            time_Calidad_S,
            MAIZ_SUAVE,
            "ThReady_MS",
            "MAIZ SUAVE"
        );
    }

    return NULL;
}

// Hilo 11: Producto final de trigo suave
void *ThReady_T(void *arg)
{
    Fabrica *fabrica = (Fabrica *)arg;

    while (1)
    {
        finalizarSnack(
            &fabrica->calidad_suave,
            time_Calidad_S,
            TRIGO_SUAVE,
            "ThReady_T",
            "TRIGO SUAVE"
        );
    }

    return NULL;
}
// ==================================================
// 9. LISTADO DE LA FABRICA
// ==================================================

// Obtener el nombre del tipo de snack
static const char *nombreTipo(TipoSnack tipo)
{
    switch (tipo)
    {
        case MAIZ_SUAVE:
            return "MAIZ SUAVE";

        case MAIZ_PICANTE:
            return "MAIZ PICANTE";

        case TRIGO_SUAVE:
            return "TRIGO SUAVE";

        default:
            return "DESCONOCIDO";
    }
}

// Mostrar el contenido de un buffer bloqueado
static void mostrarBuffer(BufferCircular *buffer,
                          const char *nombre)
{
    printf("\n%s [%d/%d]\n",
           nombre, buffer->count, CAPACIDAD);

    if (buffer->count == 0)
    {
        printf("  Vacio\n");
    }

    for (int i = 0; i < buffer->count; i++)
    {
        int posicion =
            (buffer->salida + i) % CAPACIDAD;

        Snack snack = buffer->datos[posicion];

        printf("  ID: %d | Tipo: %s | Tiempo: %ld ms\n",
               snack.id,
               nombreTipo(snack.tipo),
               tiempoTranscurrido(snack.tiempo_entrada));
    }
}

// Listar una estacion de forma segura
void listarBuffer(BufferCircular *buffer,
                  const char *nombre)
{
    pthread_mutex_lock(&buffer->mutex);

    mostrarBuffer(buffer, nombre);

    pthread_mutex_unlock(&buffer->mutex);
}

// Listar todas las estaciones de la fabrica
void listarFabrica(Fabrica *fabrica)
{
    BufferCircular *estaciones[] = {
        &fabrica->extrusion_maiz,
        &fabrica->extrusion_trigo,
        &fabrica->fritura,
        &fabrica->sazonado_picante,
        &fabrica->sazonado_suave,
        &fabrica->calidad_geometrica,
        &fabrica->calidad_picante,
        &fabrica->calidad_suave
    };

    const char *nombres[] = {
        "Extrusion maiz",
        "Extrusion trigo",
        "Fritura",
        "Sazonado picante",
        "Sazonado suave",
        "Calidad geometrica",
        "Calidad picante",
        "Calidad suave"
    };

    int total = 0;

    // Bloquear todas las estaciones
    for (int i = 0; i < 8; i++)
    {
        pthread_mutex_lock(&estaciones[i]->mutex);
    }

    printf("\n========================================\n");
    printf("       ESTADO DE LA FABRICA\n");
    printf("========================================\n");

    printf("Tiempo de funcionamiento: %.2f segundos\n",
           tiempoTranscurrido(tiempo_PRST) / 1000.0);

    for (int i = 0; i < 8; i++)
    {
        mostrarBuffer(estaciones[i], nombres[i]);

        total += estaciones[i]->count;
    }

    printf("\n----------------------------------------\n");
    printf("TOTAL SNACKS EN ESTACIONES: %d\n", total);
    printf("========================================\n");

    // Desbloquear en orden inverso
    for (int i = 7; i >= 0; i--)
    {
        pthread_mutex_unlock(&estaciones[i]->mutex);
    }
}
// ==================================================
// 10. OPTIMIZACION DE FUNCIONES
// ==================================================

// Funcion generica de transporte entre estaciones

