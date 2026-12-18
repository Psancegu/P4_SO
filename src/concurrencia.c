#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "concurrencia.h"

/* Reserva memoria para un bloque de n líneas de BUFFER_SIZE bytes.
 * Devuelve 1 si va bien y 0 si hay error de memoria. */
int cell_init(cell *c, size_t n) {
    if (c == NULL || n == 0 || n > SIZE_MAX / BUFFER_SIZE) {
        return 0;
    }

    c->nelems = 0;
    c->lines = malloc(n * sizeof(char *));
    if (c->lines == NULL) {
        return 0;
    }

    char *datos = malloc(n * BUFFER_SIZE);
    if (datos == NULL) {
        free(c->lines);
        c->lines = NULL;
        return 0;
    }

    for (size_t i = 0; i < n; i++) {
        c->lines[i] = datos + (i * BUFFER_SIZE);
    }

    return 1;
}

/* Libera la memoria dinámica asociada a un bloque */
void cell_destroy(cell *c) {
    if (c == NULL || c->lines == NULL) {
        return;
    }

    free(c->lines[0]);
    free(c->lines);
    c->lines = NULL;
    c->nelems = 0;
}

/* Intercambia el contenido de dos bloques (punteros y nelems) sin copiar cadenas */
void cell_swap(cell *a, cell *b) {
    cell aux = *a;
    *a = *b;
    *b = aux;
}

/* Inicializa la estructura compartida de resultados y su mutex.
 * Devuelve 1 si va bien y 0 si falla. */
int resultados_init(ResultadosCompartidos *r, EstructuraDatos *stats, int k) {
    if (r == NULL || stats == NULL || k <= 0) {
        return 0;
    }

    r->stats = stats;
    r->k = k;
    if (pthread_mutex_init(&r->mtx, NULL) != 0) {
        fprintf(stderr, "Error: no se ha podido inicializar el mutex de resultados\n");
        return 0;
    }

    return 1;
}

/* Actualiza las estadísticas compartidas con todas las filas analizadas de un bloque */
void resultados_actualizar_bloque(ResultadosCompartidos *r, const ResumenFila *resumenes, size_t n) {
    if (n == 0) {
        return;
    }

    pthread_mutex_lock(&r->mtx);
    for (size_t i = 0; i < n; i++) {
        actualizar_estadisticas(&r->stats[resumenes[i].id], &resumenes[i]);
    }
    pthread_mutex_unlock(&r->mtx);
}

/* Destruye el mutex de resultados */
void resultados_destroy(ResultadosCompartidos *r) {
    if (r == NULL) {
        return;
    }

    pthread_mutex_destroy(&r->mtx);
}

/* Analiza todas las líneas de un bloque fuera de cualquier mutex y vuelca
 * el resumen en ResultadosCompartidos. Devuelve 1 si va bien y 0 si hay error. */
int procesar_bloque(cell *bloque, ResumenFila *resumenes, int k, ResultadosCompartidos *res) {
    size_t validas = 0;

    for (size_t i = 0; i < bloque->nelems; i++) {
        int estado = analizar_linea(bloque->lines[i], k, 0, &resumenes[validas]);
        if (estado < 0) {
            return 0;
        }
        if (estado == 1) {
            validas++;
        }
    }

    if (validas > 0) {
        resultados_actualizar_bloque(res, resumenes, validas);
    }

    return 1;
}
