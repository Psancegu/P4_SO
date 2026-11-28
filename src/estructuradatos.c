#include <stdio.h>
#include <stdlib.h>
#include "estructuradatos.h"

/* Libera toda la memoria dinámica asociada al array de EstructuraDatos */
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

/* Imprime en stdout la tabla TSV para los IDs con al menos una fila.
 * Devuelve 1 si va bien y 0 si hay algún error. */
int imprimir_resultados(const EstructuraDatos *stats, int k) {
    if (stats == NULL || k < 0) {
        fprintf(stderr, "Error: datos de resultados invalidos al imprimir\n");
        return 0;
    }

    printf("ID\tCODI_EOI\tMAGNITUD\tUNIDAD\tMIN\tFECHA_MIN\tHORA_MIN\t"
           "MAX\tFECHA_MAX\tHORA_MAX\tPRESENTES\tAUSENTES\n");

    for (int i = 0; i < k; i++) {
        if (stats[i].filas == 0) {
            continue;
        }

        if (stats[i].tiene_extremos == 0) {
            printf("%d\t%s\t%d\t%s\tNA\tNA\tNA\tNA\tNA\tNA\t%ld\t%ld\n",
                   i,
                   stats[i].codi_eoi,
                   stats[i].magnitud,
                   stats[i].unidad,
                   stats[i].presentes,
                   stats[i].ausentes);
        } else {
            printf("%d\t%s\t%d\t%s\t%.3f\t%s\t%02d\t%.3f\t%s\t%02d\t%ld\t%ld\n",
                   i,
                   stats[i].codi_eoi,
                   stats[i].magnitud,
                   stats[i].unidad,
                   stats[i].min_val,
                   stats[i].min_fecha,
                   stats[i].min_hora,
                   stats[i].max_val,
                   stats[i].max_fecha,
                   stats[i].max_hora,
                   stats[i].presentes,
                   stats[i].ausentes);
        }
    }

    if (ferror(stdout)) {
        fprintf(stderr, "Error escribiendo la salida por stdout\n");
        return 0;
    }

    return 1;
}