#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "estructuradatos.h"
#include "catalogo.h"
#include "medidas.h"
#include "concurrencia.h"

/* Encapsula el acceso al fichero compartido de medidas con su mutex */
typedef struct {
    FILE *f;
    pthread_mutex_t mtx;
    int error_lectura;
} LectorCompartido;

/* Argumentos que recibe cada hilo trabajador */
typedef struct {
    LectorCompartido *lector;
    ResultadosCompartidos *resultados;
    size_t tam_bloque;
    int k;
    int error;
} ArgsParalelo;

/* Inicializa el lector compartido y su mutex.
 * Devuelve 1 si va bien y 0 si falla. */
static int lector_init(LectorCompartido *l, FILE *f) {
    if (l == NULL || f == NULL) {
        return 0;
    }

    l->f = f;
    l->error_lectura = 0;
    if (pthread_mutex_init(&l->mtx, NULL) != 0) {
        fprintf(stderr, "Error: no se ha podido inicializar el mutex de lectura\n");
        return 0;
    }

    return 1;
}

/* Lee hasta max_filas líneas consecutivas del fichero compartido en un bloque privado.
 * Devuelve el número de líneas leídas (0 cuando se alcanza EOF o error). */
static size_t lector_leer_bloque(LectorCompartido *l, cell *bloque, size_t max_filas) {
    size_t leidas = 0;

    pthread_mutex_lock(&l->mtx);
    while (leidas < max_filas && fgets(bloque->lines[leidas], BUFFER_SIZE, l->f) != NULL) {
        leidas++;
    }
    if (ferror(l->f)) {
        l->error_lectura = 1;
    }
    pthread_mutex_unlock(&l->mtx);

    bloque->nelems = leidas;
    return leidas;
}

/* Destruye el mutex del lector compartido */
static void lector_destroy(LectorCompartido *l) {
    if (l == NULL) {
        return;
    }

    pthread_mutex_destroy(&l->mtx);
}

/* Función ejecutada por cada uno de los H hilos trabajadores */
static void *hilo_trabajador(void *arg) {
    ArgsParalelo *datos = (ArgsParalelo *)arg;

    cell bloque;
    if (!cell_init(&bloque, datos->tam_bloque)) {
        fprintf(stderr, "Error: no hay memoria para el bloque privado de un hilo\n");
        datos->error = 1;
        return NULL;
    }

    ResumenFila *resumenes = malloc(datos->tam_bloque * sizeof(ResumenFila));
    if (resumenes == NULL) {
        fprintf(stderr, "Error: no hay memoria para los resumenes de un hilo\n");
        cell_destroy(&bloque);
        datos->error = 1;
        return NULL;
    }

    /* Cada hilo pide bloques, los analiza fuera del mutex y actualiza resultados */
    while (1) {
        size_t leidas = lector_leer_bloque(datos->lector, &bloque, datos->tam_bloque);
        if (leidas == 0) {
            break;
        }

        if (!procesar_bloque(&bloque, resumenes, datos->k, datos->resultados)) {
            datos->error = 1;
            break;
        }
    }

    free(resumenes);
    cell_destroy(&bloque);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Uso: %s <catalogo.csv> <medidas.csv> <H> <N>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int num_hilos = 0;
    int tam_bloque = 0;
    if (!a_entero(argv[3], &num_hilos) || num_hilos <= 0 ||
        !a_entero(argv[4], &tam_bloque) || tam_bloque <= 0) {
        fprintf(stderr, "Error: H y N deben ser enteros positivos\n");
        fprintf(stderr, "Uso: %s <catalogo.csv> <medidas.csv> <H> <N>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *ruta_catalogo = argv[1];
    const char *ruta_medidas = argv[2];

    FILE *f_catalogo = fopen(ruta_catalogo, "r");
    if (f_catalogo == NULL) {
        fprintf(stderr, "Error: no se ha podido abrir el fichero de catalogo '%s'\n", ruta_catalogo);
        return EXIT_FAILURE;
    }

    FILE *f_medidas = fopen(ruta_medidas, "r");
    if (f_medidas == NULL) {
        fprintf(stderr, "Error: no se ha podido abrir el fichero de medidas '%s'\n", ruta_medidas);
        fclose(f_catalogo);
        return EXIT_FAILURE;
    }

    EstructuraDatos *stats = NULL;
    int k = 0;

    if (!cargar_catalogo(f_catalogo, &stats, &k)) {
        fclose(f_catalogo);
        fclose(f_medidas);
        return EXIT_FAILURE;
    }

    fclose(f_catalogo);
    f_catalogo = NULL;

    if (!validar_cabecera_medidas(f_medidas)) {
        liberar_catalogo(stats, k);
        fclose(f_medidas);
        return EXIT_FAILURE;
    }

    LectorCompartido lector;
    if (!lector_init(&lector, f_medidas)) {
        liberar_catalogo(stats, k);
        fclose(f_medidas);
        return EXIT_FAILURE;
    }

    ResultadosCompartidos resultados;
    if (!resultados_init(&resultados, stats, k)) {
        lector_destroy(&lector);
        liberar_catalogo(stats, k);
        fclose(f_medidas);
        return EXIT_FAILURE;
    }

    pthread_t *hilos = malloc((size_t)num_hilos * sizeof(pthread_t));
    ArgsParalelo *args = malloc((size_t)num_hilos * sizeof(ArgsParalelo));
    if (hilos == NULL || args == NULL) {
        fprintf(stderr, "Error: no hay memoria para crear los hilos\n");
        free(hilos);
        free(args);
        resultados_destroy(&resultados);
        lector_destroy(&lector);
        liberar_catalogo(stats, k);
        fclose(f_medidas);
        return EXIT_FAILURE;
    }

    int creados = 0;
    int error_creacion = 0;
    for (int i = 0; i < num_hilos; i++) {
        args[i].lector = &lector;
        args[i].resultados = &resultados;
        args[i].tam_bloque = (size_t)tam_bloque;
        args[i].k = k;
        args[i].error = 0;

        if (pthread_create(&hilos[i], NULL, hilo_trabajador, &args[i]) != 0) {
            fprintf(stderr, "Error: no se ha podido crear el hilo %d\n", i);
            error_creacion = 1;
            break;
        }
        creados++;
    }

    for (int i = 0; i < creados; i++) {
        pthread_join(hilos[i], NULL);
    }

    int hubo_error = error_creacion || lector.error_lectura;
    if (lector.error_lectura) {
        fprintf(stderr, "Error leyendo el fichero de medidas\n");
    }
    for (int i = 0; i < creados; i++) {
        if (args[i].error) {
            hubo_error = 1;
        }
    }

    free(hilos);
    free(args);
    resultados_destroy(&resultados);
    lector_destroy(&lector);
    fclose(f_medidas);
    f_medidas = NULL;

    if (hubo_error) {
        liberar_catalogo(stats, k);
        return EXIT_FAILURE;
    }

    int ok_salida = imprimir_resultados(stats, k);
    liberar_catalogo(stats, k);

    if (!ok_salida) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
