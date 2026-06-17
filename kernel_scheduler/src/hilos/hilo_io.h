#ifndef HILO_IO
#define HILO_IO

#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

#include "./utils.h"
#include "./utils/protocolo.h"
#include "utils/serializacion.h"
#include "manejo_syscalls/manejo_io/sleep.h"
#include "manejo_syscalls/manejo_io/stdin.h"
#include "manejo_syscalls/manejo_io/stdout.h"
#include "planificador/planificador.h"

typedef struct info_io {
    int socket;
    tipo_io tipo;
} info_io;

void hilo_io(int socket_io);
void* fin_io(void* arg);

#endif