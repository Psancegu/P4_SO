#ifndef CONCURRENCIA_H
#define CONCURRENCIA_H

#include <stddef.h>
#include <pthread.h>
#include "estructuradatos.h"
#include "medidas.h"

/* Bloque de hasta N líneas de BUFFER_SIZE (512) bytes */
typedef struct {
    size_t nelems;
    char **lines;
} cell;

/* Estructura compartida de resultados protegida por su propio mutex */
typedef struct {
    EstructuraDatos *stats;
    int k;
    pthread_mutex_t mtx;
} ResultadosCompartidos;

int cell_init(cell *c, size_t n);
void cell_destroy(cell *c);
void cell_swap(cell *a, cell *b);

int resultados_init(ResultadosCompartidos *r, EstructuraDatos *stats, int k);
void resultados_actualizar_bloque(ResultadosCompartidos *r, const ResumenFila *resumenes, size_t n);
void resultados_destroy(ResultadosCompartidos *r);

int procesar_bloque(cell *bloque, ResumenFila *resumenes, int k, ResultadosCompartidos *res);

#endif
