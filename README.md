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
