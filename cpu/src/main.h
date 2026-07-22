#ifndef CLIENT_H_
#define CLIENT_H_

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include<utils/protocolo.h>
#include<utils/serializacion.h>
#include<./instrucciones.h>
#include<./conexiones.h>
#include<configuracion.h>
#include <pthread.h>

#include "../../utils/src/utils/socket.h"
#include "../../utils/src/utils/protocolo.h"





extern int finalizar;
extern char* id_cpu;
extern uint32_t pid;
extern uint32_t tam_max_segmento;
extern bool proceso_en_ejecucion;
extern bool hay_interrupcion;
extern t_motivo_desalojo motivo_interrupcion;
extern pthread_mutex_t mutex_ejecucion;
extern pthread_mutex_t mutex_memory_sticks;
extern pthread_cond_t  cond_tam_inicializado;
extern t_contexto_ejecucion* contexto_actual;

extern t_list* memory_sticks;

extern int conexion_kernel_scheduler; 

extern int conexion_kernel_memory;



#endif 
