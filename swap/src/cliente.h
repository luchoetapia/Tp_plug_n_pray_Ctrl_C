#ifndef CLIENTE_H
#define CLIENTE_H

#include<stdio.h>
#include<stdlib.h>
#include<signal.h>
#include<unistd.h>
#include<netdb.h>
#include<string.h>
#include<commons/log.h>
#include<commons/config.h>

#include "utils/socket.h"
#include "utils/protocolo.h"
#include "utils/serializacion.h"
#include "utils/config.h"

typedef struct {
    char* ip_kernelMemory;
    char* puerto_kernelMemory;
} t_config_swap;

t_config_swap leer_configuracion(t_log* logger);
int init_cliente(t_log* logger, char* ip_kernelMemory , char* puerto_kernelMemory);
void esperar_mensajes_kernel_memory(int socket_kernel, t_log* logger);

#endif