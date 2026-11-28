#include <stdio.h>
#include <stdlib.h>
#include "estructuradatos.h"
#include "catalogo.h"
#include "medidas.h"

/* CONDICIONES LECTURA
 * Tamaño máximo de línea de Lectura 512 Bytes
 * Se reservaran 512 bytes para incluir el carácter nulo al final /0
 */

/* CONDICIONES ESCRITURA
 * Para cada ID hay que imprimir:
 * ID, CODI_EOI, Código Magnitud, unidad, mínimo, fecha del mínimo, hora del mínimo, máximo, fecha del máximo, hora del maíxmo, medidas presentes y medidas ausentes.
 * Se printean con TABS y los valores máximo y mínimo se imprimen con printf("%.3f") y la hora con dos cifras.
 * A la hora de calcular mínimio y máximo hay que recorrer la lista de horasy ir actualizando un O(n) clásico.
 */

/* CASOS LÍMITE Y ERRORES
 * Los ids que no tienen ocurrencias en filas no se imprimen 
 * Un fichero que solo contiene la cabecera produce la cabecera y devuelve código de salida 0.
 * Cada campo de horario debe estar vacío o contener un número decimal finito copmleto.
 * Si falla, se indica por stderr, el numero de linea del fichero contanto la cabecera como 1 y termina con EXIT_FAILURE
*/

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <catalogo.csv> <medidas.csv>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *ruta_catalogo = argv[1];
    const char *ruta_medidas = argv[2];

    FILE *f_catalogo = fopen(ruta_catalogo, "r");
    if (f_catalogo == NULL) {
        fprintf(stderr, "Error: no se ha podido abrir el fichero de catalogo '%s'\n", ruta_catalogo);
        return EXIT_FAILURE;
    }

    FILE *f_medidas = fopen(ruta_medidas, "r");
    if (f_medidas == NULL) {
        fprintf(stderr, "Error: no se ha podido abrir el fichero de medidas '%s'\n", ruta_medidas);
        fclose(f_catalogo);
        return EXIT_FAILURE;
    }

    EstructuraDatos *stats = NULL;
    int k = 0;

    if (!cargar_catalogo(f_catalogo, &stats, &k)) {
        fclose(f_catalogo);
        fclose(f_medidas);
        return EXIT_FAILURE;
    }

    fclose(f_catalogo);
    f_catalogo = NULL;

    if (!procesar_medidas(f_medidas, stats, k)) {
        liberar_catalogo(stats, k);
        fclose(f_medidas);
        return EXIT_FAILURE;
    }

    fclose(f_medidas);
    f_medidas = NULL;

    int ok_salida = imprimir_resultados(stats, k);
    liberar_catalogo(stats, k);

    if (!ok_salida) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
