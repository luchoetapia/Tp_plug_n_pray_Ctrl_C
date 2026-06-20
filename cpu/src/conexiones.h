#ifndef CONEXIONES_H_
#define CONEXIONES_H_

#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include "configuracion.h" 
#include "main.h"
#include "./instrucciones.h"
#include<utils/protocolo.h>
#include<utils/serializacion.h>

typedef struct {
    int socket;
    t_log* logger;
} t_conexion;

typedef struct {
    char* ip;
    char* puerto;
    uint32_t tamanio;
    int socket;
    t_log* logger;

} t_memory_stick_conexion;

void identificarse_con_servidor(int socket, t_log* logger);
void* gestionar_kernel_memory(void* args);
void* gestionar_kernel_scheduler(void* args);
void* gestionar_memory_stick(void* args);


#endif