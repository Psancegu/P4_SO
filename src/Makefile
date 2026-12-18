CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=gnu11
PTHREAD_FLAGS = -pthread
LDFLAGS = -lm

BASE_SRCS = estructuradatos.c catalogo.c medidas.c
BASE_HDRS = estructuradatos.h catalogo.h medidas.h

all: secuencial paralelo prodcons

secuencial: secuencial.c $(BASE_SRCS) $(BASE_HDRS)
	$(CC) $(CFLAGS) secuencial.c $(BASE_SRCS) -o secuencial $(LDFLAGS)

paralelo: paralelo.c concurrencia.c concurrencia.h $(BASE_SRCS) $(BASE_HDRS)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) paralelo.c concurrencia.c $(BASE_SRCS) -o paralelo $(LDFLAGS)

prodcons: prodcons.c concurrencia.c concurrencia.h $(BASE_SRCS) $(BASE_HDRS)
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) prodcons.c concurrencia.c $(BASE_SRCS) -o prodcons $(LDFLAGS)

clean:
	rm -f secuencial paralelo prodcons *.o
