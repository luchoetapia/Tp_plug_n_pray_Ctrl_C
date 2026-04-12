#ifndef SERVER_H
#define SERVER_H


#include<stdio.h>
#include<stdlib.h>
#include<signal.h>
#include<unistd.h>
#include<sys/socket.h>
#include<netdb.h>
#include<string.h>
#include<commons/log.h>
#include<commons/config.h>

typedef struct
{
	char* stick_port;

} struct_config;

struct_config leer_configuracion(t_log* logger);
#endif
