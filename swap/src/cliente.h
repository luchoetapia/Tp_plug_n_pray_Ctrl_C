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
    char* log_level;
    char* swap_file_path;
    uint32_t swap_file_size;
    uint32_t block_size;
    char* ip_kernelMemory;
    char* puerto_kernelMemory;
} t_config_swap;

t_config_swap leer_configuracion(t_log* logger);
int init_cliente(t_log* logger, char* ip_kernelMemory , char* puerto_kernelMemory);

#endif