#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "estructuradatos.h"
#include "catalogo.h"
#include "medidas.h"
#include "concurrencia.h"

/* Monitor del búfer circular de B bloques compartido entre productor y consumidores */
typedef struct {
    cell *buffer;
    size_t capacidad;
    size_t in;
    size_t out;
    size_t count;
    int cerrado;
    pthread_mutex_t mtx;
    pthread_cond_t no_lleno;
    pthread_cond_t no_vacio;
} MonitorBuffer;

/* Argumentos que recibe cada hilo consumidor */
typedef struct {
    MonitorBuffer *monitor;
    ResultadosCompartidos *resultados;
    size_t tam_bloque;
    int k;
    int error;
} ArgsConsumidor;

/* Inicializa el monitor con B bloques de tamaño N.
 * Devuelve 1 si va bien y 0 si falla. */
static int monitor_init(MonitorBuffer *m, size_t capacidad, size_t tam_bloque) {
    if (m == NULL || capacidad == 0 || tam_bloque == 0) {
        return 0;
    }

    m->buffer = malloc(capacidad * sizeof(cell));
    if (m->buffer == NULL) {
        fprintf(stderr, "Error: no hay memoria para el bufer del monitor\n");
        return 0;
    }

    for (size_t i = 0; i < capacidad; i++) {
        if (!cell_init(&m->buffer[i], tam_bloque)) {
            fprintf(stderr, "Error: no hay memoria para los bloques del monitor\n");
            for (size_t j = 0; j < i; j++) {
                cell_destroy(&m->buffer[j]);
            }
            free(m->buffer);
            m->buffer = NULL;
            return 0;
        }
    }

    m->capacidad = capacidad;
    m->in = 0;
    m->out = 0;
    m->count = 0;
    m->cerrado = 0;

    if (pthread_mutex_init(&m->mtx, NULL) != 0) {
        fprintf(stderr, "Error: no se ha podido inicializar el mutex del monitor\n");
        for (size_t i = 0; i < capacidad; i++) {
            cell_destroy(&m->buffer[i]);
        }
        free(m->buffer);
        m->buffer = NULL;
        return 0;
    }

    if (pthread_cond_init(&m->no_lleno, NULL) != 0) {
        fprintf(stderr, "Error: no se ha podido inicializar la condicion no_lleno\n");
        pthread_mutex_destroy(&m->mtx);
        for (size_t i = 0; i < capacidad; i++) {
            cell_destroy(&m->buffer[i]);
        }
        free(m->buffer);
        m->buffer = NULL;
        return 0;
    }

    if (pthread_cond_init(&m->no_vacio, NULL) != 0) {
        fprintf(stderr, "Error: no se ha podido inicializar la condicion no_vacio\n");
        pthread_cond_destroy(&m->no_lleno);
        pthread_mutex_destroy(&m->mtx);
        for (size_t i = 0; i < capacidad; i++) {
            cell_destroy(&m->buffer[i]);
        }
        free(m->buffer);
        m->buffer = NULL;
        return 0;
    }

    return 1;
}

/* Inserta un bloque lleno del productor intercambiándolo por uno vacío del búfer */
static void monitor_insertar(MonitorBuffer *m, cell *bloque_prod) {
    pthread_mutex_lock(&m->mtx);

    while (m->count == m->capacidad) {
        pthread_cond_wait(&m->no_lleno, &m->mtx);
    }

    cell_swap(&m->buffer[m->in], bloque_prod);
    m->in = (m->in + 1) % m->capacidad;
    m->count++;

    /* Solo hay un bloque nuevo disponible: basta despertar a un consumidor */
    pthread_cond_signal(&m->no_vacio);

    pthread_mutex_unlock(&m->mtx);
}

/* Extrae un bloque lleno para un consumidor intercambiándolo por su bloque ya procesado.
 * Devuelve 1 si se extrajo un bloque o 0 si el monitor está cerrado y vacío. */
static int monitor_extraer(MonitorBuffer *m, cell *bloque_cons) {
    pthread_mutex_lock(&m->mtx);

    while (m->count == 0 && !m->cerrado) {
        pthread_cond_wait(&m->no_vacio, &m->mtx);
    }

    if (m->count == 0 && m->cerrado) {
        pthread_mutex_unlock(&m->mtx);
        return 0;
    }

    cell_swap(&m->buffer[m->out], bloque_cons);
    m->out = (m->out + 1) % m->capacidad;
    m->count--;

    /* Solo existe un único productor: signal es suficiente */
    pthread_cond_signal(&m->no_lleno);

    pthread_mutex_unlock(&m->mtx);
    return 1;
}

/* Marca el monitor como cerrado y despierta a todos los consumidores en espera */
static void monitor_cerrar(MonitorBuffer *m) {
    pthread_mutex_lock(&m->mtx);
    m->cerrado = 1;
    pthread_cond_broadcast(&m->no_vacio);
    pthread_mutex_unlock(&m->mtx);
}

/* Libera los B bloques del búfer y destruye las primitivas de sincronización */
static void monitor_destroy(MonitorBuffer *m) {
    if (m == NULL) {
        return;
    }

    if (m->buffer != NULL) {
        for (size_t i = 0; i < m->capacidad; i++) {
            cell_destroy(&m->buffer[i]);
        }
        free(m->buffer);
        m->buffer = NULL;
    }

    pthread_cond_destroy(&m->no_vacio);
    pthread_cond_destroy(&m->no_lleno);
    pthread_mutex_destroy(&m->mtx);
}

/* Función ejecutada por cada uno de los H hilos consumidores */
static void *hilo_consumidor(void *arg) {
    ArgsConsumidor *datos = (ArgsConsumidor *)arg;

    cell bloque_cons;
    if (!cell_init(&bloque_cons, datos->tam_bloque)) {
        fprintf(stderr, "Error: no hay memoria para el bloque de un consumidor\n");
        datos->error = 1;
        return NULL;
    }

    ResumenFila *resumenes = malloc(datos->tam_bloque * sizeof(ResumenFila));
    if (resumenes == NULL) {
        fprintf(stderr, "Error: no hay memoria para los resumenes de un consumidor\n");
        cell_destroy(&bloque_cons);
        datos->error = 1;
        return NULL;
    }

    /* Extrae bloques hasta que el monitor esté cerrado y vacío */
    while (monitor_extraer(datos->monitor, &bloque_cons)) {
        if (!procesar_bloque(&bloque_cons, resumenes, datos->k, datos->resultados)) {
            datos->error = 1;
        }
    }

    free(resumenes);
    cell_destroy(&bloque_cons);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 6) {
        fprintf(stderr, "Uso: %s <catalogo.csv> <medidas.csv> <H> <N> <B>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int num_consumidores = 0;
    int tam_bloque = 0;
    int capacidad_buffer = 0;
    if (!a_entero(argv[3], &num_consumidores) || num_consumidores <= 0 ||
        !a_entero(argv[4], &tam_bloque) || tam_bloque <= 0 ||
        !a_entero(argv[5], &capacidad_buffer) || capacidad_buffer <= 0) {
        fprintf(stderr, "Error: H, N y B deben ser enteros positivos\n");
        fprintf(stderr, "Uso: %s <catalogo.csv> <medidas.csv> <H> <N> <B>\n", argv[0]);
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

    ResultadosCompartidos resultados;
    if (!resultados_init(&resultados, stats, k)) {
        liberar_catalogo(stats, k);
        fclose(f_medidas);
        return EXIT_FAILURE;
    }

    MonitorBuffer monitor;
    if (!monitor_init(&monitor, (size_t)capacidad_buffer, (size_t)tam_bloque)) {
        resultados_destroy(&resultados);
        liberar_catalogo(stats, k);
        fclose(f_medidas);
        return EXIT_FAILURE;
    }

    cell bloque_prod;
    if (!cell_init(&bloque_prod, (size_t)tam_bloque)) {
        fprintf(stderr, "Error: no hay memoria para el bloque del productor\n");
        monitor_destroy(&monitor);
        resultados_destroy(&resultados);
        liberar_catalogo(stats, k);
        fclose(f_medidas);
        return EXIT_FAILURE;
    }

    pthread_t *hilos = malloc((size_t)num_consumidores * sizeof(pthread_t));
    ArgsConsumidor *args = malloc((size_t)num_consumidores * sizeof(ArgsConsumidor));
    if (hilos == NULL || args == NULL) {
        fprintf(stderr, "Error: no hay memoria para crear los consumidores\n");
        free(hilos);
        free(args);
        cell_destroy(&bloque_prod);
        monitor_destroy(&monitor);
        resultados_destroy(&resultados);
        liberar_catalogo(stats, k);
        fclose(f_medidas);
        return EXIT_FAILURE;
    }

    int creados = 0;
    int error_creacion = 0;
    for (int i = 0; i < num_consumidores; i++) {
        args[i].monitor = &monitor;
        args[i].resultados = &resultados;
        args[i].tam_bloque = (size_t)tam_bloque;
        args[i].k = k;
        args[i].error = 0;

        if (pthread_create(&hilos[i], NULL, hilo_consumidor, &args[i]) != 0) {
            fprintf(stderr, "Error: no se ha podido crear el consumidor %d\n", i);
            error_creacion = 1;
            break;
        }
        creados++;
    }

    /* El hilo principal actúa como único productor leyendo bloques de hasta N filas */
    int error_lectura = 0;
    if (!error_creacion) {
        while (1) {
            size_t leidas = 0;
            while (leidas < (size_t)tam_bloque &&
                   fgets(bloque_prod.lines[leidas], BUFFER_SIZE, f_medidas) != NULL) {
                leidas++;
            }

            if (leidas > 0) {
                bloque_prod.nelems = leidas;
                monitor_insertar(&monitor, &bloque_prod);
            }

            if (ferror(f_medidas)) {
                error_lectura = 1;
                break;
            }

            if (leidas < (size_t)tam_bloque) {
                break;
            }
        }
    }

    /* Cerramos el monitor para que los consumidores terminen tras vaciar el búfer */
    monitor_cerrar(&monitor);

    for (int i = 0; i < creados; i++) {
        pthread_join(hilos[i], NULL);
    }

    int hubo_error = error_creacion || error_lectura;
    if (error_lectura) {
        fprintf(stderr, "Error leyendo el fichero de medidas\n");
    }
    for (int i = 0; i < creados; i++) {
        if (args[i].error) {
            hubo_error = 1;
        }
    }

    free(hilos);
    free(args);
    cell_destroy(&bloque_prod);
    monitor_destroy(&monitor);
    resultados_destroy(&resultados);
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
