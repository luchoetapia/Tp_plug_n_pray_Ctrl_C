#ifndef KER_MEM_H
#define KER_MEM_H

#include <stdio.h>
#include <stdlib.h>
#include <commons/collections/queue.h>
#include <pthread.h>

#include "utils.h"
#include "procesos.h"
#include "./../src/utils/protocolo.h"
#include "./../src/utils/serializacion.h"
#include <semaphore.h>

void* hilo_ker_mem(void* arg);
int solicitar_asignacion_memoria(t_pcb* pcb);
#endif