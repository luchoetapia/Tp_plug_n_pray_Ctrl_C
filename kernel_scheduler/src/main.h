#ifndef MAIN_KERNEL_SCHEDULER
#define MAIN_KERNEL_SCHEDULER

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <pthread.h>
#include <readline/readline.h>

#include "utils/socket.h"
#include "utils.h"
#include "./manejo_cliente.h"
#include "./hilos/hilo_ker_mem.h"
#include "conexiones/conexion_ker_mem.h"
#include "conexiones/conexiones_cpu.h"
#include "planificador/planificador.h"
#include "manejo_syscalls/syscall.h"

char* get_config(char* clave);
int conexion_ker_mem();
void* iniciar_proceso_0(void* arg);

#endif