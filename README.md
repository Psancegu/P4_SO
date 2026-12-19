# Análisis Concurrente de Calidad del Aire (XVPCA)

![Language](https://img.shields.io/badge/Language-C%20(GNU11)-blue)
![Concurrency](https://img.shields.io/badge/Concurrency-POSIX%20Threads-orange)
![Memory](https://img.shields.io/badge/Valgrind-0%20Leaks-brightgreen)

Proyecto de programación concurrente en C desarrollado para **Sistemas Operativos 2** (Universitat de Barcelona). Procesa registros históricos de la *Xarxa de Vigilància i Previsió de la Contaminació Atmosfèrica* (**XVPCA**, Generalitat de Catalunya) —más de 3,6 millones de filas diarias con 24 medidas horarias cada una— para calcular extremos (mínimo y máximo con fecha/hora determinista en empates) y conteo de medidas presentes/ausentes por pareja estación-contaminante.

El objetivo del proyecto es comparar tres arquitecturas de ejecución produciendo una salida **idéntica byte a byte**:
1. **Secuencial (`secuencial`)**: implementación base monohilo.
2. **Lectura compartida (`paralelo`)**: `H` hilos trabajadores leen bloques de `N` líneas bajo exclusión mutua (`pthread_mutex_t`), analizan el texto fuera de la sección crítica y vuelcan los resultados con un segundo mutex independiente.
3. **Productor–Consumidor con monitor (`prodcons`)**: el hilo principal actúa como productor leyendo bloques de `N` líneas hacia un búfer circular de capacidad `B` protegido por un monitor (`pthread_mutex_t` + `pthread_cond_t`), mientras `H` consumidores los procesan. La transferencia entre hilos se realiza mediante **intercambio de punteros (`cell_swap`)** sin copiar cadenas de texto.

---

## Estructura del Repositorio

```text
.
├── data/
│   ├── catalogo.csv              # Catálogo de parejas estación-contaminante (IDs 0..K-1)
│   └── XVPCA_small.csv           # Subconjunto reducido para pruebas rápidas
├── src/
│   ├── Makefile                  # Compilación de las tres versiones (-Wall -Wextra -O2 -std=gnu11)
│   ├── secuencial.c              # Versión 1: ejecución secuencial
│   ├── paralelo.c                # Versión 2: hilos POSIX con lectura compartida por bloques
│   ├── prodcons.c                # Versión 3: productor-consumidor mediante monitor circular
│   ├── concurrencia.c / .h       # Bloques (cell), intercambio por punteros y actualización protegida
│   ├── estructuradatos.c / .h    # Estructuras de estadísticas, salida TSV y liberación de memoria
│   ├── catalogo.c / .h           # Carga y validación del catálogo
│   ├── medidas.c / .h            # Parseo de filas CSV, validación y cálculo de extremos
│   └── tests/                    # Casos de prueba unitarios (válidos, errores y salida esperada)
│       ├── test_catalogo_valido.csv
│       ├── test_medidas_valido.csv
│       ├── salida_valida_esperada.tsv
│       ├── test_catalogo_errores.csv
│       └── test_medidas_errores.csv
├── Enunciado.pdf                 # Especificación original del proyecto
└── README.md
```

> **Nota:** El dataset completo (`data/XVPCA.csv`, ~3,65M filas) está excluido del repositorio por tamaño mediante `.gitignore`.

---

## Compilación y Uso

### Compilación

Desde la raíz del repositorio:

```bash
make -C src all
```

Para limpiar binarios y archivos objeto:

```bash
make -C src clean
```

### Ejecución

Todas las versiones imprimen por `stdout` una tabla **TSV** ordenada por `ID` con 12 columnas (`ID`, `CODI_EOI`, `MAGNITUD`, `UNIDAD`, `MIN`, `FECHA_MIN`, `HORA_MIN`, `MAX`, `FECHA_MAX`, `HORA_MAX`, `PRESENTES`, `AUSENTES`) y envían diagnósticos de error a `stderr`.

- **Secuencial**:
  ```bash
  ./src/secuencial data/catalogo.csv data/XVPCA_small.csv
  ```
- **Paralelo** (`H` = hilos trabajadores, `N` = líneas por bloque):
  ```bash
  ./src/paralelo data/catalogo.csv data/XVPCA_small.csv 4 100
  ```
- **Productor–Consumidor** (`H` = consumidores, `N` = líneas por bloque, `B` = capacidad del búfer en bloques):
  ```bash
  ./src/prodcons data/catalogo.csv data/XVPCA_small.csv 4 10 4
  ```

---

## Verificación y Tests

La carpeta `src/tests/` incluye casos límite (una medida, ceros, valores negativos, empates de extremos, horas ausentes, IDs sin medidas presentes) y su salida de referencia `salida_valida_esperada.tsv`, además de ficheros con errores de formato para validar el manejo de errores en `secuencial`.

```bash
./src/secuencial src/tests/test_catalogo_valido.csv src/tests/test_medidas_valido.csv > /tmp/out_valido.tsv
diff -u src/tests/salida_valida_esperada.tsv /tmp/out_valido.tsv
```

Si `diff` no produce salida, el resultado coincide exactamente con el esperado. El mismo procedimiento se utiliza para verificar que `paralelo` y `prodcons` generan una salida idéntica a `secuencial` bajo cualquier combinación de `H`, `N` y `B`.

---

## Perfilado y Análisis de Memoria

### Callgrind (versión secuencial sobre `XVPCA_small.csv`)

El perfilado con `valgrind --tool=callgrind` (compilado con `-O2 -g`) muestra que el coste computacional se concentra en el parseo de texto y la conversión a punto flotante (`procesar_medidas` + `a_double` / `strtod`), lo que justifica sacar completamente el análisis de líneas fuera de las secciones críticas:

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

### Memcheck

Las tres versiones han sido verificadas con `valgrind --tool=memcheck --leak-check=full`, obteniendo **0 errores y 0 bytes fugados** en todos los casos:

- `secuencial`: `0 bytes in 0 blocks` (`1,558 allocs, 1,558 frees`)
- `paralelo` (`H=2, N=10`): `0 bytes in 0 blocks`, `0 errors`
- `prodcons` (`H=2, N=10, B=2`): `0 bytes in 0 blocks` (`1,575 allocs, 1,575 frees`)

---

## Resultados de Rendimiento

Mediciones realizadas sobre el dataset completo (`XVPCA.csv`) compilado con `-O2` usando `/usr/bin/time -f "real=%e user=%U sys=%S"`:

### Lectura compartida (`paralelo`) vs. Secuencial (`real = 2.73s`)

| Configuración | `real` (s) | `user` (s) | `sys` (s) | Aceleración ($S$) |
| :--- | :---: | :---: | :---: | :---: |
| `secuencial` | 2.73 | 2.70 | 0.03 | 1.00× |
| `H=1, N=1` | 2.92 | 2.88 | 0.03 | 0.93× |
| `H=1, N=100` | 2.90 | 2.86 | 0.03 | 0.94× |
| `H=1, N=1000` | 2.96 | 2.92 | 0.03 | 0.92× |
| `H=2, N=1` | 1.88 | 3.54 | 0.15 | 1.45× |
| `H=2, N=10` | 1.61 | 3.14 | 0.06 | 1.70× |
| `H=2, N=100` | 1.55 | 3.06 | 0.04 | 1.76× |
| `H=2, N=1000` | 1.58 | 3.10 | 0.04 | 1.73× |
| `H=4, N=1` | 1.93 | 5.94 | 1.05 | 1.41× |
| **`H=4, N=100`** | **1.10** | **4.31** | **0.06** | **2.48×** |
| `H=4, N=1000` | 1.25 | 4.93 | 0.06 | 2.18× |

### Productor–Consumidor (`prodcons`, `N=10`) vs. Secuencial (`real = 2.78s`)

| Configuración | `real` (s) | `user` (s) | `sys` (s) | Aceleración ($S$) |
| :--- | :---: | :---: | :---: | :---: |
| `secuencial` | 2.78 | 2.74 | 0.03 | 1.00× |
| `H=1, N=10, B=1` | 3.15 | 3.56 | 0.54 | 0.88× |
| `H=1, N=10, B=4` | 3.19 | 3.59 | 0.53 | 0.87× |
| `H=2, N=10, B=1` | 1.84 | 3.86 | 0.60 | 1.51× |
| `H=2, N=10, B=4` | 1.72 | 3.70 | 0.37 | 1.62× |
| `H=4, N=10, B=1` | 1.68 | 6.06 | 0.94 | 1.65× |
| **`H=4, N=10, B=4`** | **1.40** | **5.79** | **0.45** | **1.99×** |

### Conclusiones clave
- Con `N=1` y múltiples hilos (`H=4`), la contención sobre los mutex dispara el tiempo de sistema (`sys=1.05s`). Agrupar líneas en bloques (`N=100`) amortiza la sincronización y alcanza una aceleración de **2.48×**.
- En `prodcons`, aumentar la capacidad del búfer de `B=1` a `B=4` reduce el bloqueo entre productor y consumidores (bajando `sys` de `0.94s` a `0.45s` con `H=4`) y mejora el tiempo real hasta **1.40s** (**1.99×**).
