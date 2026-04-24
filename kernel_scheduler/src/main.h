#ifndef MAIN_KERNEL_SCHEDULER
#define MAIN_KERNEL_SCHEDULER

#include <stdlib.h>
#include <stdio.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <pthread.h>
#include <readline/readline.h>

#include "utils/socket.h"
#include "utils.h"
#include "./manejo_cliente.h"
#include "./hilos/hilo_ker_mem.h"

char* get_config(char* clave);
int conexion_ker_mem();


#endif