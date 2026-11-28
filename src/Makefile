CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=gnu11
LDFLAGS = -lm

all: secuencial

secuencial: secuencial.c estructuradatos.c catalogo.c medidas.c estructuradatos.h catalogo.h medidas.h
	$(CC) $(CFLAGS) secuencial.c estructuradatos.c catalogo.c medidas.c -o secuencial $(LDFLAGS)

clean:
	rm -f secuencial *.o