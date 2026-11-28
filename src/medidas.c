#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "estructuradatos.h"

/* Quita el '\n' o '\r' del final de la cadena si existen */
static void quitar_salto(char *linea) {
    size_t len = strlen(linea);
    while (len > 0 && (linea[len - 1] == '\n' || linea[len - 1] == '\r')) {
        linea[len - 1] = '\0';
        len--;
    }
}

/* Convierte un texto a entero positivo (máximo 9 dígitos para evitar desbordamiento) */
static int a_entero(const char *texto, int *numero) {
    if (texto == NULL || texto[0] == '\0') {
        return 0;
    }

    size_t digitos = 0;
    for (size_t i = 0; texto[i] != '\0'; i++) {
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

/* Convierte un texto a double (admite signo '-' o '+' y punto decimal '.') */
static int a_double(const char *texto, double *numero) {
    if (texto == NULL || texto[0] == '\0') {
        return 0;
    }

    size_t i = 0;
    if (texto[i] == '-' || texto[i] == '+') {
        i++;
    }

    size_t digitos = 0;
    int puntos = 0;

    while (texto[i] != '\0') {
        if (texto[i] >= '0' && texto[i] <= '9') {
            digitos++;
        } else if (texto[i] == '.') {
            puntos++;
            if (puntos > 1) {
                return 0;
            }
        } else {
            return 0;
        }
        i++;
    }

    if (digitos == 0) {
        return 0;
    }

    *numero = atof(texto);
    return 1;
}

/* Comprueba que la fecha tenga formato AAAA-MM-DD */
static int fecha_valida(const char *fecha) {
    if (fecha == NULL || strlen(fecha) != 10) {
        return 0;
    }

    for (size_t i = 0; i < 10; i++) {
        if (i == 4 || i == 7) {
            if (fecha[i] != '-') {
                return 0;
            }
        } else {
            if (fecha[i] < '0' || fecha[i] > '9') {
                return 0;
            }
        }
    }

    return 1;
}

/* Devuelve 1 si (fecha_a, hora_a) es cronológicamente anterior a (fecha_b, hora_b) */
static int es_mas_antiguo(const char *fecha_a, int hora_a, const char *fecha_b, int hora_b) {
    int cmp = strcmp(fecha_a, fecha_b);
    if (cmp < 0) {
        return 1;
    }
    if (cmp == 0 && hora_a < hora_b) {
        return 1;
    }
    return 0;
}

/* Procesa el fichero de medidas y actualiza las estadísticas en stats[0..k-1].
 * Devuelve 1 si va bien y 0 si hay algún error. */
int procesar_medidas(FILE *f_medidas, EstructuraDatos *stats, int k) {
    if (f_medidas == NULL || stats == NULL || k <= 0) {
        return 0;
    }

    char linea[BUFFER_SIZE];
    int num_linea = 0;

    /* Leemos la línea de la cabecera */
    if (fgets(linea, BUFFER_SIZE, f_medidas) == NULL) {
        if (ferror(f_medidas)) {
            fprintf(stderr, "Error en medidas linea 1: fallo de lectura\n");
            return 0;
        }
        fprintf(stderr, "Error en medidas linea 1: fichero vacio\n");
        return 0;
    }
    num_linea++;
    quitar_salto(linea);

    const char *cabecera_esperada =
        "ID,FECHA,H01,H02,H03,H04,H05,H06,H07,H08,H09,H10,H11,H12,"
        "H13,H14,H15,H16,H17,H18,H19,H20,H21,H22,H23,H24";

    if (strcmp(linea, cabecera_esperada) != 0) {
        fprintf(stderr, "Error en medidas linea %d: cabecera incorrecta\n", num_linea);
        return 0;
    }

    /* Leemos cada registro diario */
    while (fgets(linea, BUFFER_SIZE, f_medidas) != NULL) {
        num_linea++;
        quitar_salto(linea);

        if (linea[0] == '\0') {
            continue;
        }

        /* Separar los 26 campos por comas (conservando campos horarios vacíos) */
        char *campos[26] = {NULL}; // Tenemos un vector de pointers de donde empieza cada campo enl a string linea.
        char *actual = linea; // Definimos la actual como la primera letra.
        int col = 0;

        /* Vamos avanzando en el bucle y canviamos las comas por \0 para diferenciar a la hora de leer*/
        while (col < 26) {
            campos[col] = actual;
            col++;
            char *coma = strchr(actual, ',');
            if (coma == NULL) {
                break;
            }
            *coma = '\0';
            actual = coma + 1;
        }

        /* Chekcs de formato de la línea*/
        if (col < 26) {
            fprintf(stderr, "Error en medidas linea %d: se esperaban 26 campos, pero se han encontrado %d\n", num_linea, col);
            return 0;
        }

        if (strchr(actual, ',') != NULL) {
            fprintf(stderr, "Error en medidas linea %d: se esperaban 26 campos, pero se han encontrado mas de 26\n", num_linea);
            return 0;
        }

        /* Validamos ID y comprobamos que exista en el catálogo de 0 a k-1 */
        int id = 0;
        if (!a_entero(campos[0], &id) || id < 0 || id >= k) {
            fprintf(stderr, "Error en medidas linea %d: ID invalido o fuera de rango\n", num_linea);
            return 0;
        }

        /* Validamos el formato AAAA-MM-DD de la fecha */
        if (!fecha_valida(campos[1])) {
            fprintf(stderr, "Error en medidas linea %d: FECHA invalida\n", num_linea);
            return 0;
        }

        /* Procesamos las 24 columnas horarias (H01 en campos[2] hasta H24 en campos[25]) */
        for (int h = 1; h <= 24; h++) {
            const char *campo_hora = campos[1 + h];

            if (campo_hora[0] == '\0') {
                stats[id].ausentes++;
            } else {
                double valor = 0.0;
                if (!a_double(campo_hora, &valor)) {
                    fprintf(stderr, "Error en medidas linea %d: valor numerico invalido en H%02d\n", num_linea, h);
                    return 0;
                }

                stats[id].presentes++;

                if (stats[id].tiene_extremos == 0) {
                    stats[id].min_val = valor;
                    strcpy(stats[id].min_fecha, campos[1]);
                    stats[id].min_hora = h;

                    stats[id].max_val = valor;
                    strcpy(stats[id].max_fecha, campos[1]);
                    stats[id].max_hora = h;

                    stats[id].tiene_extremos = 1;
                } else {
                    // Perdonadme por este if pero es que al usar la función la condición queda así de larga
                    // Ya tenemos la fecha en campos[1], la hora está en la iteración actual, y accedmos a las hora y fecha actuales en la tabla.
                    if (valor < stats[id].min_val || (valor == stats[id].min_val && es_mas_antiguo(campos[1], h, stats[id].min_fecha, stats[id].min_hora))) {
                        stats[id].min_val = valor;
                        strcpy(stats[id].min_fecha, campos[1]);
                        stats[id].min_hora = h;
                    }

                    // Mismo caso que antes pero con mayor
                    if (valor > stats[id].max_val || (valor == stats[id].max_val && es_mas_antiguo(campos[1], h, stats[id].max_fecha, stats[id].max_hora))) { 
                        stats[id].max_val = valor;
                        strcpy(stats[id].max_fecha, campos[1]);
                        stats[id].max_hora = h;
                    }
                }
            }
        }

        stats[id].filas++;
    }

    /* If para comprobar si falló mid-lectura */
    if (ferror(f_medidas)) {
        fprintf(stderr, "Error en medidas linea %d: fallo durante la lectura\n", num_linea + 1);
        return 0;
    }

    return 1;
}