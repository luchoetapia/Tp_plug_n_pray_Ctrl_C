#ifndef HILO_CPU
#define HILO_CPU

#include <stdio.h>
#include <stdlib.h>
#include <commons/collections/queue.h>
#include <pthread.h>
#include "utils.h"
#include "procesos.h"
#include "./utils/serializacion.h"
#include <semaphore.h>
#include "./manejo_io.h"

void* hilo_cpu(void* arg);
void guardar_nuevo_en_new(char* path);

#endif