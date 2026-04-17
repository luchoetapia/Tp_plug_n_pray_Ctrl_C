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
#include "utils/serializacion.h"

#include "utils/socket.h"

typedef struct {
    char* ip_kernel;
    char* puerto_kernel;
} t_config_io;

t_config_io leer_configuracion(t_log*);
int init_cliente(t_log*, char*, char*);

#endif

