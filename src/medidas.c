#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "estructuradatos.h"
#include "medidas.h"
#include "catalogo.h"

/* Convierte un texto a double (admite signo '-' o '+' y punto decimal '.') */
int a_double(const char *texto, double *numero) {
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
int fecha_valida(const char *fecha) {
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
int es_mas_antiguo(const char *fecha_a, int hora_a, const char *fecha_b, int hora_b) {
    int cmp = strcmp(fecha_a, fecha_b);
    if (cmp < 0) {
        return 1;
    }
    if (cmp == 0 && hora_a < hora_b) {
        return 1;
    }
    return 0;
}

/* Lee y valida la línea de cabecera del fichero de medidas.
 * Devuelve 1 si es correcta y 0 si hay algún error. */
int validar_cabecera_medidas(FILE *f_medidas) {
    if (f_medidas == NULL) {
        return 0;
    }

    char linea[BUFFER_SIZE];

    /* Leemos la línea de la cabecera */
    if (fgets(linea, BUFFER_SIZE, f_medidas) == NULL) {
        if (ferror(f_medidas)) {
            fprintf(stderr, "Error en medidas linea 1: fallo de lectura\n");
            return 0;
        }
        fprintf(stderr, "Error en medidas linea 1: fichero vacio\n");
        return 0;
    }
    quitar_salto(linea);

    const char *cabecera_esperada =
        "ID,FECHA,H01,H02,H03,H04,H05,H06,H07,H08,H09,H10,H11,H12,"
        "H13,H14,H15,H16,H17,H18,H19,H20,H21,H22,H23,H24";

    if (strcmp(linea, cabecera_esperada) != 0) {
        fprintf(stderr, "Error en medidas linea 1: cabecera incorrecta\n");
        return 0;
    }

    return 1;
}

/* Analiza una única línea de medidas y guarda el resultado en *out (thread-safe).
 * Si num_linea > 0, indica el número de línea en los mensajes de error.
 * Devuelve 1 si es válida, 0 si es una línea vacía a saltar, o -1 si hay error. */
int analizar_linea(char *linea, int k, int num_linea, ResumenFila *out) {
    quitar_salto(linea);

    if (linea[0] == '\0') {
        return 0;
    }

    /* Separar los 26 campos por comas (conservando campos horarios vacíos) */
    char *campos[26] = {NULL}; // Vector de punteros a donde empieza cada campo en la string linea.
    char *actual = linea;      // Definimos la actual como la primera letra.
    int col = 0;

    /* Vamos avanzando en el bucle y cambiamos las comas por '\0' para diferenciar a la hora de leer */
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

    /* Checks de formato de la línea */
    if (col < 26) {
        if (num_linea > 0) {
            fprintf(stderr, "Error en medidas linea %d: se esperaban 26 campos, pero se han encontrado %d\n", num_linea, col);
        } else {
            fprintf(stderr, "Error en medidas: se esperaban 26 campos, pero se han encontrado %d\n", col);
        }
        return -1;
    }

    if (strchr(actual, ',') != NULL) {
        if (num_linea > 0) {
            fprintf(stderr, "Error en medidas linea %d: se esperaban 26 campos, pero se han encontrado mas de 26\n", num_linea);
        } else {
            fprintf(stderr, "Error en medidas: se esperaban 26 campos, pero se han encontrado mas de 26\n");
        }
        return -1;
    }

    /* Validamos ID y comprobamos que exista en el catálogo de 0 a k-1 */
    int id = 0;
    if (!a_entero(campos[0], &id) || id < 0 || id >= k) {
        if (num_linea > 0) {
            fprintf(stderr, "Error en medidas linea %d: ID invalido o fuera de rango\n", num_linea);
        } else {
            fprintf(stderr, "Error en medidas: ID invalido o fuera de rango\n");
        }
        return -1;
    }

    /* Validamos el formato AAAA-MM-DD de la fecha */
    if (!fecha_valida(campos[1])) {
        if (num_linea > 0) {
            fprintf(stderr, "Error en medidas linea %d: FECHA invalida\n", num_linea);
        } else {
            fprintf(stderr, "Error en medidas: FECHA invalida\n");
        }
        return -1;
    }

    /* Inicializamos el resumen local de esta fila */
    out->id = id;
    strcpy(out->fecha, campos[1]);
    out->min_val = 0.0;
    out->min_hora = 0;
    out->max_val = 0.0;
    out->max_hora = 0;
    out->presentes = 0;
    out->ausentes = 0;
    out->tiene_extremos = 0;

    /* Procesamos las 24 columnas horarias (H01 en campos[2] hasta H24 en campos[25]) */
    for (int h = 1; h <= NUM_HORAS; h++) {
        const char *campo_hora = campos[1 + h];

        if (campo_hora[0] == '\0') {
            out->ausentes++;
        } else {
            double valor = 0.0;
            if (!a_double(campo_hora, &valor)) {
                if (num_linea > 0) {
                    fprintf(stderr, "Error en medidas linea %d: valor numerico invalido en H%02d\n", num_linea, h);
                } else {
                    fprintf(stderr, "Error en medidas: valor numerico invalido en H%02d\n", h);
                }
                return -1;
            }

            out->presentes++;

            if (out->tiene_extremos == 0) {
                out->min_val = valor;
                out->min_hora = h;
                out->max_val = valor;
                out->max_hora = h;
                out->tiene_extremos = 1;
            } else {
                /* En una misma fila la fecha es igual y h crece (1..24),
                 * así que ante empate siempre gana la hora anterior ya guardada. */
                if (valor < out->min_val) {
                    out->min_val = valor;
                    out->min_hora = h;
                }
                if (valor > out->max_val) {
                    out->max_val = valor;
                    out->max_hora = h;
                }
            }
        }
    }

    return 1;
}

/* Fusiona el resumen de una fila en la entrada correspondiente de stats */
void actualizar_estadisticas(EstructuraDatos *dst, const ResumenFila *r) {
    dst->presentes += r->presentes;
    dst->ausentes += r->ausentes;
    dst->filas++;

    if (r->tiene_extremos == 0) {
        return;
    }

    if (dst->tiene_extremos == 0) {
        dst->min_val = r->min_val;
        strcpy(dst->min_fecha, r->fecha);
        dst->min_hora = r->min_hora;

        dst->max_val = r->max_val;
        strcpy(dst->max_fecha, r->fecha);
        dst->max_hora = r->max_hora;

        dst->tiene_extremos = 1;
    } else {
        if (r->min_val < dst->min_val ||
            (r->min_val == dst->min_val && es_mas_antiguo(r->fecha, r->min_hora, dst->min_fecha, dst->min_hora))) {
            dst->min_val = r->min_val;
            strcpy(dst->min_fecha, r->fecha);
            dst->min_hora = r->min_hora;
        }

        if (r->max_val > dst->max_val ||
            (r->max_val == dst->max_val && es_mas_antiguo(r->fecha, r->max_hora, dst->max_fecha, dst->max_hora))) {
            dst->max_val = r->max_val;
            strcpy(dst->max_fecha, r->fecha);
            dst->max_hora = r->max_hora;
        }
    }
}

/* Procesa el fichero de medidas y actualiza las estadísticas en stats[0..k-1].
 * Devuelve 1 si va bien y 0 si hay algún error. */
int procesar_medidas(FILE *f_medidas, EstructuraDatos *stats, int k) {
    if (f_medidas == NULL || stats == NULL || k <= 0) {
        return 0;
    }

    if (!validar_cabecera_medidas(f_medidas)) {
        return 0;
    }

    char linea[BUFFER_SIZE];
    int num_linea = 1;
    ResumenFila resumen;

    /* Leemos cada registro diario */
    while (fgets(linea, BUFFER_SIZE, f_medidas) != NULL) {
        num_linea++;

        int estado = analizar_linea(linea, k, num_linea, &resumen);
        if (estado < 0) {
            return 0;
        }
        if (estado == 1) {
            actualizar_estadisticas(&stats[resumen.id], &resumen);
        }
    }

    /* If para comprobar si falló mid-lectura */
    if (ferror(f_medidas)) {
        fprintf(stderr, "Error en medidas linea %d: fallo durante la lectura\n", num_linea + 1);
        return 0;
    }

    return 1;
}
