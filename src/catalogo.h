#ifndef CATALOGO_H
#define CATALOGO_H

#include <stdio.h>
#include "estructuradatos.h"

void quitar_salto(char *linea);
char *copiar_texto(const char *origen);
int a_entero(const char *texto, int *numero);
int cargar_catalogo(FILE *f_catalogo, EstructuraDatos **out_stats, int *out_k);

#endif