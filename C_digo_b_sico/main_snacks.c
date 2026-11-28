#include "snacks.h"

int main(void)
{
    Fabrica fabrica;

    pthread_t prodM, prodT;
    pthread_t fritM, fritT;
    pthread_t sazonP, sazonS;
    pthread_t calidadG, calidadPS;
    pthread_t readyMP, readyMS, readyT;

    inicializarFabrica(&fabrica);

    printf("=== FABRICA DE SNACKS ===\n");
    printf("Iniciando produccion...\n");
    printf("Introduzca l y ENTER para listar la fabrica.\n");
    printf("Pulse Ctrl+C para terminar.\n");

    // 1. Extrusion
    pthread_create(&prodM, NULL, ThProdM, &fabrica);
    pthread_create(&prodT, NULL, ThProdT, &fabrica);

    // 2. Fritura
    pthread_create(&fritM, NULL, ThFritM, &fabrica);
    pthread_create(&fritT, NULL, ThFritT, &fabrica);

    // 3. Sazonado
    pthread_create(&sazonP, NULL, ThSazonP, &fabrica);
    pthread_create(&sazonS, NULL, ThSazonS, &fabrica);

    // 4. Control de calidad
    pthread_create(&calidadG, NULL, ThCalidadG, &fabrica);
    pthread_create(&calidadPS, NULL, ThCalidadPS, &fabrica);

    // 5. Productos finalizados
    pthread_create(&readyMP, NULL, ThReady_MP, &fabrica);
    pthread_create(&readyMS, NULL, ThReady_MS, &fabrica);
    pthread_create(&readyT, NULL, ThReady_T, &fabrica);

    // 6. Interfaz de usuario
    int comando;

    while ((comando = getchar()) != EOF)
    {
        if (comando == 'l' || comando == 'L')
        {
            listarFabrica(&fabrica);
        }
    }

    // Esperar a los hilos
    pthread_join(prodM, NULL);
    pthread_join(prodT, NULL);
    pthread_join(fritM, NULL);
    pthread_join(fritT, NULL);
    pthread_join(sazonP, NULL);
    pthread_join(sazonS, NULL);
    pthread_join(calidadG, NULL);
    pthread_join(calidadPS, NULL);
    pthread_join(readyMP, NULL);
    pthread_join(readyMS, NULL);
    pthread_join(readyT, NULL);

    return 0;
}
