#ifndef MEM_SYSCALLS_H
#define MEM_SYSCALLS_H

#include <stdio.h>
#include <stdlib.h>
#include <semaphore.h>

#include "conexiones/conexion_ker_mem.h"
#include "utils.h"
#include "utils/serializacion.h"
#include "utils/protocolo.h"

bool ejecutar_mem_alloc(uint32_t pid, uint32_t id_segmento, int size, int socket_cpu);
void ejecutar_mem_free(uint32_t pid, uint32_t id_segmento, int socket_cpu);

#endif