#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "estructuradatos.h"

/* Quita el '\n' o '\r' del final de la cadena si existen */
static void quitar_salto(char *linea) {
    size_t len = strlen(linea);
    while (len > 0 && (linea[len - 1] == '\n' || linea[len - 1] == '\r')) { // Esto es para evitar los carretes
        linea[len - 1] = '\0';
        len--;
    }
}

/* Reserva memoria y copia una cadena de texto */
static char *copiar_texto(const char *origen) {
    size_t len = strlen(origen);
    char *copia = malloc(len + 1);
    if (copia == NULL) {
        return NULL;
    }
    strcpy(copia, origen);
    return copia;
}

/* Convesión a entero simple, mira que cada dígito esté entre 0 y 9 y si hay más de 9 dígitos fuera (overflow)*/
static int a_entero(const char *texto, int *numero) {
    if (texto == NULL || texto[0] == '\0') {
        return 0;
    }

    int digitos = 0;
    for (int i = 0; texto[i] != '\0'; i++) {
        if (texto[i] < '0' || texto[i] > '9') {
            return 0;
        }
        digitos++;
        if (digitos > 9) {
            return 0;
        }
    }

    *numero = atoi(texto);
    return 1;
}

/* Libera toda la memoria reservada para el catálogo */
void liberar_catalogo(EstructuraDatos *stats, int k) {
    if (stats == NULL) {
        return;
    }

    for (int i = 0; i < k; i++) {
        free(stats[i].codi_eoi);
        free(stats[i].unidad);
    }
    free(stats);
}

/* Carga catalogo.csv en un array dinámico de K elementos.
 * Devuelve 1 si va bien y 0 si hay algún error. */
int cargar_catalogo(FILE *f_catalogo, EstructuraDatos **out_stats, int *out_k) {
    /* Definimos el buffer de línea y el número de línea para el control de errores */
    char linea[BUFFER_SIZE];
    int num_linea = 0;

    /* Leemos la línea de la cabecera */
    if (fgets(linea, BUFFER_SIZE, f_catalogo) == NULL) {
        fprintf(stderr, "Error: el catalogo esta vacio o no se puede leer\n");
        return 0;
    }
    num_linea++;
    quitar_salto(linea);

    /* Comprobamos que la cabecera sea correcta */
    if (strcmp(linea, "ID,CODI_EOI,ESTACION,MAGNITUD,CONTAMINANTE,UNIDAD") != 0) {
        fprintf(stderr, "Error en catalogo linea %d: cabecera incorrecta\n", num_linea);
        return 0;
    }

    /* Definimos capacidad que es diámica y k (número de elementos vistos)*/
    int capacidad = 64;
    int k = 0;

    /* Reservamos Memoria */
    EstructuraDatos *stats = malloc((size_t)capacidad * sizeof(EstructuraDatos));
    if (stats == NULL) {
        fprintf(stderr, "Error: no hay memoria para el catalogo\n");
        return 0;
    }

    /* Ahora empezamos a leer las lineas, en el enunciado dice que la primera no cabecera es la 2 (no tocar)*/
    while (fgets(linea, BUFFER_SIZE, f_catalogo) != NULL) {
        num_linea++;
        quitar_salto(linea);

        /* En caso de línea vacía saltamos */
        if (linea[0] == '\0') {
            continue;
        }

        /* Separar los 6 campos por comas (sin perder campos vacíos como ESTACION) */
        char *campos[6] = {NULL}; // Definimos 6 punteros a null
        char *actual = linea; // Definimos un puntero a la primera posición
        int col = 0;


        /* Bucle para iterar sobre la línea y modificando las comas por '\0' */
        while (col < 6) {
            campos[col] = actual;
            col++;
            char *coma = strchr(actual, ',');
            if (coma == NULL) {
                break;
            }
            *coma = '\0';
            actual = coma + 1;
        }

        /* Gestión de Errores en el formato */
        if (col < 6) {
            fprintf(stderr, "Error en catalogo linea %d: se esperaban 6 campos, pero se han encontrado %d\n", num_linea, col);
            liberar_catalogo(stats, k);
            return 0;
        }

        if (strchr(actual, ',') != NULL) {
            fprintf(stderr, "Error en catalogo linea %d: se esperaban 6 campos, pero se han encontrado mas de 6\n", num_linea);
            liberar_catalogo(stats, k);
            return 0;
        }

        /* Si el array está lleno, duplicamos su capacidad */
        if (k == capacidad) {
            int nueva_cap = capacidad * 2;
            EstructuraDatos *aux = realloc(stats, (size_t)nueva_cap * sizeof(EstructuraDatos));
            if (aux == NULL) {
                fprintf(stderr, "Error: no hay memoria al ampliar el catalogo\n");
                liberar_catalogo(stats, k);
                return 0;
            }
            stats = aux;
            capacidad = nueva_cap;
        }


        /* Parseo de valores, comprobación de formato correcto */
        int id = 0;
        int magnitud = 0;


        /* Parseo de Enteros*/
        if (!a_entero(campos[0], &id) || id != k) {
            fprintf(stderr, "Error en catalogo linea %d: ID invalido o no consecutivo\n", num_linea);
            liberar_catalogo(stats, k);
            return 0;
        }
        if (!a_entero(campos[3], &magnitud)) {
            fprintf(stderr, "Error en catalogo linea %d: MAGNITUD invalida\n", num_linea);
            liberar_catalogo(stats, k);
            return 0;
        }

        /* Parseo de Textos*/
        stats[k].codi_eoi = copiar_texto(campos[1]);
        stats[k].unidad = copiar_texto(campos[5]);
        if (stats[k].codi_eoi == NULL || stats[k].unidad == NULL) {
            fprintf(stderr, "Error: no hay memoria para guardar textos del catalogo\n");
            free(stats[k].codi_eoi);
            free(stats[k].unidad);
            liberar_catalogo(stats, k);
            return 0;
        }

        /* Asignación de Valores por defecto */
        stats[k].magnitud = magnitud;
        stats[k].min_val = 0.0;
        stats[k].min_fecha[0] = '\0';
        stats[k].min_hora = 0;
        stats[k].max_val = 0.0;
        stats[k].max_fecha[0] = '\0';
        stats[k].max_hora = 0;
        stats[k].presentes = 0;
        stats[k].ausentes = 0;
        stats[k].filas = 0;
        stats[k].tiene_extremos = 0;

        k++;
    }

    /* If para comprobar si falló mid-lectura */
    if (ferror(f_catalogo)) {
        fprintf(stderr, "Error leyendo el catalogo\n");
        liberar_catalogo(stats, k);
        return 0;
    }

    /* Asignación de los valores por deferencia */
    *out_stats = stats;
    *out_k = k;
    return 1;
}