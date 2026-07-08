#ifndef SERVER_H
#define SERVER_H

#include<stdio.h>
#include<stdlib.h>
#include<pthread.h>
#include<signal.h>
#include<unistd.h>
#include<netdb.h>
#include<string.h>
#include<commons/log.h>
#include<commons/config.h>
#include "utils/socket.h"
#include "utils/serializacion.h"
#include "utils/protocolo.h"

typedef struct
{
	char* stick_port;
	char* ip_stick;
    int memory_delay;
} struct_config;

extern void* espacio_memoria_real;
extern t_log* logger;
extern struct_config st_config;
extern uint32_t tamanio_memoria;
extern pthread_mutex_t mutex_espacio_memoria;

struct_config leer_configuracion(t_log* logger, char* archivo_config);
int init_server(t_log* logger, char* stick_port);
int establecer_conexion(t_log* logger, int servidor);
void hilo_cliente_cpu(void* arg);
void write_fisico(uint32_t offset, void* datos, uint32_t tamanio);
void* read_fisico(uint32_t offset, uint32_t tamanio);

#endif
