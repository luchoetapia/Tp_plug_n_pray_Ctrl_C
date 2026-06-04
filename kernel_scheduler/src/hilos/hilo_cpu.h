#ifndef HILO_CPU
#define HILO_CPU

#include <commons/collections/queue.h>
#include <pthread.h>
#include "utils.h"
#include "./utils/serializacion.h"
#include <semaphore.h>
#include "./manejo_io.h"
#include "conexiones/conexiones_cpu.h"
#include "planificador/planificador.h"
#include "manejo_syscalls/syscall.h"

void hilo_cpu(int* conexion_cpu);
void* solicitud_proceso_nuevo(void* arg);
void solicitud_fin_proceso(void* arg);

#endif