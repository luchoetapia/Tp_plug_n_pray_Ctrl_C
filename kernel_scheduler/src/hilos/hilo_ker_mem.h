#ifndef KER_MEM_H
#define KER_MEM_H

#include <stdio.h>
#include <stdlib.h>
#include <stdlib.h>
#include <commons/collections/queue.h>
#include <pthread.h>

#include "../utils.h"
#include "./utils/serializacion.h"
#include "./utils/protocolo.h"
#include "conexiones/conexion_ker_mem.h"
#include "manejo_syscalls/manejo_io/stdout.h"
#include "conexiones/conexiones_cpu.h"
#include "planificador/planificador.h"

#include <semaphore.h>

void* hilo_ker_mem(void* arg);
void* recibir_mensaje_stdout(void* arg);
void* lanzar_dessuspension(void* arg);
void* manejo_fin_compactacion(void* arg);
void* memoria_disponible(void* arg);
#endif