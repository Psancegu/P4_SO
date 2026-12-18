#ifndef MEDIDAS_H
#define MEDIDAS_H

#include <stdio.h>
#include "estructuradatos.h"

/* Resultado de analizar una única fila de medidas (sin tocar el array compartido stats) */
typedef struct {
    int id;
    char fecha[FECHA_LEN];
    double min_val;
    int min_hora;
    double max_val;
    int max_hora;
    long presentes;
    long ausentes;
    int tiene_extremos;
} ResumenFila;

int a_double(const char *texto, double *numero);
int fecha_valida(const char *fecha);
int es_mas_antiguo(const char *fecha_a, int hora_a, const char *fecha_b, int hora_b);
int validar_cabecera_medidas(FILE *f_medidas);
int analizar_linea(char *linea, int k, int num_linea, ResumenFila *out);
void actualizar_estadisticas(EstructuraDatos *dst, const ResumenFila *r);
int procesar_medidas(FILE *f_medidas, EstructuraDatos *stats, int k);

#endif
