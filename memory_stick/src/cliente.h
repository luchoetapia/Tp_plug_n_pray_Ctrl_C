#ifndef CLIENTE_H
#define CLIENTE_H


#include<stdio.h>
#include<stdlib.h>
#include<signal.h>
#include<unistd.h>
#include<sys/socket.h>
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
} t_config_io;

t_config_io leer_configuracion_cliente(t_log* logger);
int init_cliente(t_log* logger, char* ip_kernelMemory , char* puerto_kernelMemory);

#endif