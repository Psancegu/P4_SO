#ifndef MEDIDAS_H
#define MEDIDAS_H

#include <stdio.h>
#include "estructuradatos.h"

int a_double(const char *texto, double *numero);
int fecha_valida(const char *fecha);
int es_mas_antiguo(const char *fecha_a, int hora_a, const char *fecha_b, int hora_b);
int procesar_medidas(FILE *f_medidas, EstructuraDatos *stats, int k);

#endif