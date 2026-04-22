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

typedef enum {
    IO_STDIN,
    IO_STDOUT,
    IO_SLEEP
} tipo_io;

t_config_io leer_configuracion(t_log* logger, char* path_config);
int init_cliente(t_log*, char*, char*);
tipo_io obtener_tipo_io(char* tipo_io, t_log* logger);
void atender_io(int conexion_kernel, t_log* logger, tipo_io tipo);

#endif

