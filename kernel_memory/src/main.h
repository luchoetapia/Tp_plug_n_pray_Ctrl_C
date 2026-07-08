#ifndef KERNEL_MEMORY_MAIN_H
#define KERNEL_MEMORY_MAIN_H

#include <commons/config.h>
#include <commons/log.h>
#include <errno.h>
#include <string.h>
#include <utils/socket.h>
#include <pthread.h>
#include <utils.h>
#include <atencion_cliente.h>
#include <globales.h>
#include <swap/conexion_swap.h>


void terminar_servidor(int server_df, t_log *logger, t_config* config);

#endif //KERNEL_MEMORY_MAIN_H