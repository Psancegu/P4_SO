#include <stdio.h>
#include <stdlib.h>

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


    // Comprobación de argumentos de entrada
    if (argc != 3) {
        printf("Uso: %s catalogo.csv datos.csv\n", argv[0]);
        return 1;
    }

    FILE *f_catalogo = fopen(argv[1], "r");
    if (!f_catalogo) {
        perror("Error al abrir el catalogo");
        return EXIT_FAILURE;
    }

    FILE *f_datos = fopen(argv[2], "r");
    if (!f_datos) {
        perror("Error al abrir el fichero de datos");
        fclose(f_catalogo);
        return EXIT_FAILURE;
    }

    return 0;
}


