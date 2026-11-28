#include <SDL2/SDL.h>
#include <stdio.h>
#include "texto.h"
#include "conexion.h"
#include "validacion.h"
#include "fifo.h"
#include "conservacion.h"
static int grafica = 0;
#include "mediciones.h"


#define WIDTH 1280
#define HEIGHT 800

static SDL_Color blanco = {240, 245, 255, 255};
static SDL_Color gris = {148, 163, 184, 255};
static SDL_Color azul = {96, 165, 250, 255};
static SDL_Color verde = {34, 197, 94, 255};
static SDL_Color amarillo = {250, 204, 21, 255};

static int pagina = 0;
static int cantidades[8] = {0};
static int indiceEstacion = 0;

static void rect(SDL_Renderer *r,
                 int x, int y, int w, int h,
                 int red, int green, int blue)
{
    SDL_Rect area = {x, y, w, h};
    SDL_SetRenderDrawColor(r, red, green, blue, 255);
    SDL_RenderFillRect(r, &area);
}

static void linea(SDL_Renderer *r,
                  int x1, int y1, int x2, int y2)
{
    SDL_SetRenderDrawColor(r, 100, 116, 139, 255);
    SDL_RenderDrawLine(r, x1, y1, x2, y2);
}

static void flecha(SDL_Renderer *r,
                   int x1, int y1, int x2, int y2)
{
    linea(r, x1, y1, x2, y2);

    if (x2 > x1) {
        linea(r, x2, y2, x2-7, y2-5);
        linea(r, x2, y2, x2-7, y2+5);
    } else if (y2 > y1) {
        linea(r, x2, y2, x2-5, y2-7);
        linea(r, x2, y2, x2+5, y2-7);
    }
}

static void cabecera(SDL_Renderer *r)
{
    rect(r, 0, 0, 1280, 110, 30, 41, 59);
    rect(r, 20, 20, 90, 70, 180, 30, 45);

    texto(r, "UPV", 32, 30, 30, blanco);

    texto(r, "Universitat Politècnica de València",
          130, 12, 24, blanco);

    texto(r, "Máster en Automática e Informática Industrial",
          130, 45, 17, gris);

    texto(r, "Fábrica de alimentos",
          130, 73, 16, azul);

    texto(r, "Ruizhe Wang", 1040, 20, 22, blanco);
    texto(r, "Proyecto académico", 1040, 55, 15, gris);
}

static void menu(SDL_Renderer *r)
{
    const char *nombres[] = {
        "Monitorización",
        "Configuración",
        "Validación"
    };

    rect(r, 0, 110, 200, 630, 24, 34, 50);

    texto(r, "CONTROL HMI", 20, 128, 17, gris);

    for (int i = 0; i < 3; i++) {
        int y = 175 + i * 70;

        if (pagina == i)
            rect(r, 12, y, 176, 52, 37, 99, 235);
        else
            rect(r, 12, y, 176, 52, 51, 65, 85);

        texto(r, nombres[i], 23, y+13, 17, blanco);
    }

    texto(r, "Sistema industrial", 18, 650, 15, gris);
    texto(r, "HMI V1.0", 18, 678, 15, azul);
}

static void estacion(SDL_Renderer *r,
                     int x, int y,
                     const char *nombre,
                     const char *detalle)
{
    int cantidad = cantidades[indiceEstacion++];
    SDL_Color color;
    const char *estado;
    char mensaje[64];

    if (cantidad >= CAPACIDAD) {
        color = (SDL_Color){239, 68, 68, 255};
        estado = "LLENO";
    } else if (cantidad >= CAPACIDAD * 0.8) {
        color = amarillo;
        estado = "ALTA CARGA";
    } else if (cantidad == 0) {
        color = gris;
        estado = "VACIO";
    } else {
        color = verde;
        estado = "ACTIVO";
    }

    rect(r, x, y, 140, 92, 51, 65, 85);

    rect(r, x, y, 140, 4,
         color.r, color.g, color.b);

    texto(r, nombre, x+9, y+12, 15, blanco);
    texto(r, detalle, x+9, y+35, 13, gris);

    rect(r, x+120, y+38, 9, 9,
         color.r, color.g, color.b);

    rect(r, x+10, y+61, 120, 9, 15, 23, 42);

    rect(r, x+10, y+61,
         120 * cantidad / CAPACIDAD, 9,
         color.r, color.g, color.b);

    snprintf(mensaje, sizeof(mensaje),
             "%d/%d | %s",
             cantidad, CAPACIDAD, estado);

    texto(r, mensaje, x+10, y+72, 12, color);
}

static void indicadores(SDL_Renderer *r)
{
    rect(r, 1020, 130, 240, 590, 30, 41, 59);

    texto(r, "ESTADO GENERAL", 1038, 150, 18, blanco);

    texto(r, "Sistema", 1038, 205, 16, gris);
    texto(r, "EN MARCHA", 1038, 235, 21, verde);

    texto(r, "Producidos", 1038, 300, 17, gris);
    Estadisticas datos;
    leerEstadisticas(&datos);

    char producidos[32];
    snprintf(producidos, sizeof(producidos),
             "%lu", datos.producidos);

    texto(r, producidos, 1038, 325, 34, blanco);

    texto(r, "Finalizados", 1038, 390, 17, gris);
    char finalizados[32];
    snprintf(finalizados, sizeof(finalizados),
             "%lu", datos.finalizados);

    texto(r, finalizados, 1038, 415, 34, blanco);

    texto(r, "En estaciones", 1038, 480, 17, gris);
    int total = 0;
    char numero[32];

    for (int i = 0; i < 8; i++)
        total += cantidades[i];

    snprintf(numero, sizeof(numero), "%d", total);
    texto(r, numero, 1038, 505, 34, blanco);

    texto(r, "Tiempo de operación", 1038, 575, 16, gris);
    long segundos = tiempoOperacion() / 1000;
    char reloj[32];

    snprintf(reloj, sizeof(reloj),
             "%02ld:%02ld:%02ld",
             segundos / 3600,
             (segundos / 60) % 60,
             segundos % 60);

    texto(r, reloj, 1038, 605, 27, blanco);
}

static void produccion(SDL_Renderer *r)
{
    rect(r, 220, 130, 780, 590, 30, 41, 59);

    texto(r, "FÁBRICA DE SNACKS",
          245, 145, 28, blanco);

    texto(r, "Monitorización del proceso productivo",
          245, 185, 17, gris);

    // Conexiones de extrusion a fritura
    linea(r, 390, 296, 410, 296);
    linea(r, 390, 456, 410, 456);
    linea(r, 410, 296, 410, 456);
    flecha(r, 410, 376, 430, 376);

    // Fritura a sazonado
    linea(r, 570, 376, 590, 376);
    linea(r, 590, 296, 590, 456);
    flecha(r, 590, 296, 610, 296);
    flecha(r, 590, 456, 610, 456);

    // Sazonado a calidad geometrica
    linea(r, 750, 296, 775, 296);
    linea(r, 750, 456, 775, 456);
    linea(r, 775, 296, 775, 456);
    flecha(r, 775, 376, 800, 376);

    // Calidad geometrica a calidad final
    linea(r, 870, 422, 870, 540);
    linea(r, 680, 540, 870, 540);
    flecha(r, 680, 540, 680, 570);
    flecha(r, 870, 540, 870, 570);

    estacion(r, 250, 250,
             "Extrusión maíz", "EX-01");

    estacion(r, 250, 410,
             "Extrusión trigo", "EX-02");

    estacion(r, 430, 330,
             "Fritura común", "FR-01");

    estacion(r, 610, 250,
             "Sazonado P.", "SZ-01 | Picante");

    estacion(r, 610, 410,
             "Sazonado S.", "SZ-02 | Suave");

    estacion(r, 800, 330,
             "Calidad geom.", "CG-01");

    estacion(r, 610, 570,
             "Calidad picante", "CP-01");

    estacion(r, 800, 570,
             "Calidad suave", "CS-01");

    texto(r, "P: Picante | S: Suave",
          245, 680, 14, gris);

    indicadores(r);
}

static void filaParametro(SDL_Renderer *r,
                          int y,
                          const char *nombre,
                          const char *valor)
{
    rect(r, 245, y, 990, 40, 51, 65, 85);

    texto(r, nombre, 265, y+9, 17, blanco);
    texto(r, valor, 1000, y+9, 17, azul);
}

static void configuracion(SDL_Renderer *r)
{
    rect(r, 220, 130, 1040, 590, 30, 41, 59);

    texto(r, "CONFIGURACIÓN DEL PROCESO",
          245, 145, 28, blanco);

    texto(r, "Parámetros nominales del programa original",
          245, 185, 17, gris);

    filaParametro(r, 225, "Capacidad por estación", "10 snacks");
    filaParametro(r, 273, "Periodo de producción de maíz", "1000 ms");
    filaParametro(r, 321, "Periodo de producción de trigo", "1500 ms");
    filaParametro(r, 369, "Tiempo de extrusión de maíz", "2000 ms");
    filaParametro(r, 417, "Tiempo de extrusión de trigo", "3000 ms");
    filaParametro(r, 465, "Tiempo de fritura", "2000 ms");
    filaParametro(r, 513, "Tiempo de sazonado", "1000 ms");
    filaParametro(r, 561, "Tiempo de calidad geométrica", "1500 ms");
    filaParametro(r, 609, "Calidad picante / suave", "2000 / 1500 ms");

    texto(r, "Edición de parámetros pendiente de integración.",
          245, 675, 16, amarillo);
}



static void validacion(SDL_Renderer *r)
{
    if (grafica == 0)
        dibujarValidacion(r);
    else if (grafica == 1)
        dibujarFIFO(r);
    else
        dibujarConservacion(r);

    const char *botones[3] = {
        "Capacidad",
        "FIFO",
        "Producción"
    };

    for (int i = 0; i < 3; i++) {

        int x = 790+i*145;

        rect(r,x,140,140,36,
             grafica == i ? 37 : 51,
             grafica == i ? 99 : 65,
             grafica == i ? 235 : 85);

        texto(r,botones[i],x+12,148,15,blanco);
    }
}

static void pie(SDL_Renderer *r)
{
    rect(r, 0, 740, 1280, 60, 24, 34, 50);

    texto(r, "Producción activa",
          20, 757, 16, amarillo);

    texto(r, "Linux | C | POSIX | SDL2",
          790, 757, 15, gris);

    rect(r, 1130, 750, 130, 40, 153, 27, 27);
    texto(r, "Salir", 1172, 757, 18, blanco);
}

int main(void)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "%s\n", SDL_GetError());
        return 1;
    }

    if (iniciarTexto() != 0) {
        fprintf(stderr, "Error al cargar la fuente\n");
        SDL_Quit();
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow(
        "UPV | Fabrica de Snacks | Ruizhe Wang",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WIDTH, HEIGHT,
        SDL_WINDOW_SHOWN
    );

    if (!window) {
        cerrarTexto();
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *r = SDL_CreateRenderer(
        window, -1,
        SDL_RENDERER_ACCELERATED |
        SDL_RENDERER_PRESENTVSYNC
    );

    if (!r)
        r = SDL_CreateRenderer(window, -1,
                               SDL_RENDERER_SOFTWARE);

    if (!r) {
        SDL_DestroyWindow(window);
        cerrarTexto();
        SDL_Quit();
        return 1;
    }

    if (iniciarProduccion() != 0) {
        fprintf(stderr, "Error al iniciar la produccion\n");
        SDL_DestroyRenderer(r);
        SDL_DestroyWindow(window);
        cerrarTexto();
        SDL_Quit();
        return 1;
    }

    SDL_Event e;
    int running = 1;

    while (running) {

        while (SDL_PollEvent(&e)) {

            if (e.type == SDL_QUIT)
                running = 0;

            if (e.type == SDL_KEYDOWN) {

                if (e.key.keysym.sym == SDLK_ESCAPE)
                    running = 0;

                if (e.key.keysym.sym == SDLK_F1)
                    pagina = 0;

                if (e.key.keysym.sym == SDLK_F2)
                    pagina = 1;

                if (e.key.keysym.sym == SDLK_F3)
                    pagina = 2;

                    pagina = 3;
            }

            if (e.type == SDL_MOUSEBUTTONDOWN &&
                e.button.button == SDL_BUTTON_LEFT) {

                int x = e.button.x;
                int y = e.button.y;

                if (pagina == 2 &&
                    y >= 140 && y <= 176) {

                    for (int i = 0; i < 3; i++) {

                        int inicioX = 790+i*145;

                        if (x >= inicioX &&
                            x <= inicioX+140)
                            grafica = i;
                    }
                }





                for (int i = 0; i < 3; i++) {
                    int inicio = 175 + i * 70;

                    if (x >= 12 && x <= 188 &&
                        y >= inicio && y <= inicio+52)
                        pagina = i;
                }

                if (x >= 1130 && x <= 1260 &&
                    y >= 750 && y <= 790)
                    running = 0;
            }
        }

        SDL_SetRenderDrawColor(r, 15, 23, 42, 255);
        SDL_RenderClear(r);

        leerEstaciones(cantidades);
        registrarMuestra(cantidades);
        registrarConservacion();
        indiceEstacion = 0;

        cabecera(r);
        menu(r);

        if (pagina == 0)
            produccion(r);
        else if (pagina == 1)
            configuracion(r);
        else if (pagina == 2)
            validacion(r);
        

        pie(r);

        SDL_RenderPresent(r);
        SDL_Delay(100);
    }

    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(window);
    cerrarTexto();
    SDL_Quit();

    return 0;
}
