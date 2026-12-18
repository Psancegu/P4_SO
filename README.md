# P4_SO

## Estructura del Repositorio
```
├── data
│   ├── catalogo.csv
│   ├── XVPCA.csv
│   └── XVPCA_small.csv
├── documentacion_funciones.md
├── enunciado_p4_proyecto_de_programaci_n_concurrente.md
├── Enunciado.pdf
├── README.md
└── src
    ├── catalogo.c
    ├── catalogo.h
    ├── concurrencia.c
    ├── concurrencia.h
    ├── estructuradatos.c
    ├── estructuradatos.h
    ├── Makefile
    ├── medidas.c
    ├── medidas.h
    ├── paralelo.c
    ├── prodcons.c
    ├── pruebas_paralelo.sh
    ├── pruebas_prodcons.sh
    ├── secuencial.c
    └── tests
        ├── salida_valida_esperada.tsv
        ├── test_catalogo_errores.csv
        ├── test_catalogo_valido.csv
        ├── test_medidas_errores.csv
        └── test_medidas_valido.csv
```

## Compilación y Ejecución

Para compilar (des del directorio padre):
```bash
cd src
make all
```

Para ejectuar (des del directorio padre):
```bash
./src/secuencial data/catalogo.csv data/XVPCA_small.csv
```

## Ejecución de Casos de Test

En la carpeta `src/tests` hay almacenados dos tipos e ficheros csv: errores, valido. Tmabién hay un fichero de salida_valida_esperada.tsv para compararlo. Los ficheros de errores paran el código (que es lo que debería hacer) y se tienen que ejectuar línea a línea. Para ejecutar los tests válidos se compara la ejecución la salida del programa con los ficheros válidos con el fichero de salida correcta, esto se puede hacer con:

```bash
cd src
./secuencial tests/test_catalogo_valido.csv tests/test_medidas_valido.csv > /tmp/out_valido.tsv
diff -u tests/salida_valida_esperada.tsv /tmp/out_valido.tsv
```

Si diff no imprime nada el output es correcto.


## Medición de Tiempos

Para medir los tiempos se usa el programa `time` de la siguiente manera:

```bash
cd src 
make
cd ..
/usr/bin/time -f "real=%e user=%U sys=%S" ./src/secuencial data/catalogo.csv data/XVPCA.csv > /dev/null
```

### Resultados Secuencial

Con el archivo pequeño `XVPCA_small.csv`, hemos tenido un tiempo real de media 0.007s.

Con el archivo grande `XVPCA.csv` la media de los  resultados ha sido:

```bash
real=2.68 user=2.63 sys=0.03
```

## Análsis con Callgrind

Se ha llevado a cabo una análisis con ña herramient callgrind de valgrind, usando:

```bash
cd src
gcc -Wall -Wextra -O2 -g secuencial.c estructuradatos.c catalogo.c medidas.c -o secuencial -lm
valgrind --tool=callgrind --callgrind-out-file=callgrind.out ./secuencial ../data/catalogo.csv ../data/XVPCA_small.csv > /dev/null
kcachegrind callgrind.out
```

Esta tabla resume lo que nos ha dado:

| Función | Origen | Llamadas (`Called`) | Coste propio (`Self`) | Coste acumulado (`Incl.`) |
| :--- | :--- | :---: | :---: | :---: |
| `main` | Propia (`secuencial.c`) | 1 | 0,00 % | 99,51 % |
| `procesar_medidas` | Propia (`medidas.c`) | 1 | 7,95 % | 81,75 % |
| `a_double` | Propia (`medidas.c`) | 41.873 | 5,76 % | 63,19 % |
| `____strtod_l_internal` | Biblioteca (`libc`) | 41.873 | 32,67 % | 56,54 % |
| `imprimir_resultados` | Propia (`estructuradatos.c`) | 1 | 0,07 % | 13,78 % |
| `__strchr_avx2` | Biblioteca (`libc`) | 65.980 | 4,20 % | 4,20 % |
| `cargar_catalogo` | Propia (`catalogo.c`) | 1 | 0,37 % | 3,13 % |
| `__strlen_avx2` | Biblioteca (`libc`) | 60.980 | 2,70 % | 2,70 % |
| `a_entero` | Propia (`catalogo.c`) | 3.907 | 0,52 % | 2,18 % |
| `fgets` | Biblioteca (`libc`) | 3.137 | 0,64 % | 1,84 % |
| `liberar_catalogo` | Propia (`estructuradatos.c`) | 1 | 0,00 % | 0,83 % |


## Análisis con Memcheck

Se ha hecho un análisis con la herramienta Memcheck de Valgrind, usando:

```bash
gcc -Wall -Wextra -O2 -g secuencial.c estructuradatos.c catalogo.c medidas.c -o secuencial -lm
valgrind --tool=memcheck --leak-check=full ./secuencial ../data/catalogo.csv ../data/XVPCA_small.csv > /dev/null
```

Nos ha dado que no hay ninguna fuga de memoria, ni accesos fuera de límites.
```out
==25181== HEAP SUMMARY:
==25181==     in use at exit: 0 bytes in 0 blocks
==25181==   total heap usage: 1,558 allocs, 1,558 frees, 231,074 bytes allocated
==25181== 
==25181== All heap blocks were freed -- no leaks are possible
==25181== 
==25181== For lists of detected and suppressed errors, rerun with: -s
==25181== ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)
```

# Código paralelo.c

## Análisis Memcheck

```
make all
valgrind --tool=memcheck --leak-check=full ./paralelo catalogo.csv XVPCA_small.csv 2 10 > /dev/null
```

No nos ha dado ningun tipo de problema de memoria:
```
==18197== HEAP SUMMARY:
==18197==     in use at exit: 0 bytes in 0 blocks
==18197==   total heap usage: 1 allocs, 1 frees, 472 bytes allocated
==18197== 
==18197== All heap blocks were freed -- no leaks are possible
==18197== 
==18197== For lists of detected and suppressed errors, rerun with: -s
==18197== ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)
```


# Testing de Corrección y tiempo con un Script de Bash

Con la ayuda de la IA hemos creado un archivo para automatizar el testing de tiempo las versiones entre secuencial y paralelo (`pruebas_paralelo.sh`):
```out
=== SECUENCIAL ===
real=2.73 user=2.70 sys=0.03
=== PARALELO ===
--- H=1 N=1 ---
real=2.92 user=2.88 sys=0.03
OK H=1 N=1
--- H=1 N=100 ---
real=2.90 user=2.86 sys=0.03
OK H=1 N=100
--- H=1 N=1000 ---
real=2.96 user=2.92 sys=0.03
OK H=1 N=1000
--- H=2 N=1 ---
real=1.88 user=3.54 sys=0.15
OK H=2 N=1
--- H=2 N=10 ---
real=1.61 user=3.14 sys=0.06
OK H=2 N=10
--- H=2 N=100 ---
real=1.55 user=3.06 sys=0.04
OK H=2 N=100
--- H=2 N=1000 ---
real=1.58 user=3.10 sys=0.04
OK H=2 N=1000
--- H=4 N=1 ---
real=1.93 user=5.94 sys=1.05
OK H=4 N=1
--- H=4 N=100 ---
real=1.10 user=4.31 sys=0.06
OK H=4 N=100
--- H=4 N=1000 ---
real=1.25 user=4.93 sys=0.06
OK H=4 N=1000
```


# Código prodcons.c

## Análisis Memcheck

```
cd src
make all
valgrind --tool=memcheck --leak-check=full ./prodcons catalogo.csv XVPCA_small.csv 2 10 2 > /dev/null
```

No nos ha dado ningun tipo de problema de memoria:
```
==19846== HEAP SUMMARY:
==19846==     in use at exit: 0 bytes in 0 blocks
==19846==   total heap usage: 1,575 allocs, 1,575 frees, 259,170 bytes allocated
==19846== 
==19846== All heap blocks were freed -- no leaks are possible
==19846== 
==19846== For lists of detected and suppressed errors, rerun with: -s
==19846== ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)
```


# Testing de Corrección y tiempo con un Script de Bash

Con la ayuda de la IA hemos creado un archivo para automatizar el testing de tiempo las versiones entre secuencial y prodcons (`pruebas_prodcons.sh`):
```out
=== SECUENCIAL ===
real=2.78 user=2.74 sys=0.03
=== PRODCONS (N=10) ===
--- H=1 N=10 B=1 ---
real=3.15 user=3.56 sys=0.54
OK H=1 N=10 B=1
--- H=1 N=10 B=4 ---
real=3.19 user=3.59 sys=0.53
OK H=1 N=10 B=4
--- H=2 N=10 B=1 ---
real=1.84 user=3.86 sys=0.60
OK H=2 N=10 B=1
--- H=2 N=10 B=4 ---
real=1.72 user=3.70 sys=0.37
OK H=2 N=10 B=4
--- H=4 N=10 B=1 ---
real=1.68 user=6.06 sys=0.94
OK H=4 N=10 B=1
--- H=4 N=10 B=4 ---
real=1.40 user=5.79 sys=0.45
OK H=4 N=10 B=4

```
