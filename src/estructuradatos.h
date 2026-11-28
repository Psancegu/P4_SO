#ifndef ESTRUCTURADATOS_H
#define ESTRUCTURADATOS_H

#define BUFFER_SIZE 512
#define NUM_HORAS 24
#define FECHA_LEN 11  /* "AAAA-MM-DD" + '\0' */

typedef struct {
    char *codi_eoi; /* No podemos convertirlo a int porque 0000002 se truncaria a 2*/
    int magnitud; /* Valores Enteros difrentes */
    char *unidad;

    double min_val;
    char min_fecha[FECHA_LEN];
    int min_hora;     /* Valores entre 1 y 24 */

    double max_val;
    char max_fecha[FECHA_LEN];
    int max_hora;     /* Valores entre 1 y 24 */

    long presentes;   /* Por si hace overflow en el fichero grande*/
    long ausentes;    /* Por si hace overflow en el fichero grande*/
    long filas;       /* Por si hace overflow en el fichero grande*/
    int tiene_extremos;
} EstructuraDatos;


void liberar_catalogo(EstructuraDatos *stats, int k);
int imprimir_resultados(const EstructuraDatos *stats, int k);

#endif