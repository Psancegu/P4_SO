# P4_SO

## Estructura del Repositorio
```
├── data
│   ├── catalogo.csv
│   ├── XVPCA.csv
│   └── XVPCA_small.csv
├── Enunciado.pdf
├── README.md
└── src
    ├── Makefile
    └── secuencial.c
```

## Compilación y Ejecución

Para compilar (des del directorio padre):
```bash
cd src
make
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
