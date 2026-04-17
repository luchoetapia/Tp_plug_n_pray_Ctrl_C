#ifndef KERNEL_MEMORY_MAIN_H
#define KERNEL_MEMORY_MAIN_H

#include <commons/config.h>
#include <commons/log.h>
#include <utils/socket.h>
#include <utils/serializacion.h>
#include <utils/protocolo.h>
#include <commons/string.h>
#include <stdio.h>
#include <pthread.h>
#include <utils.h>

typedef struct {
    int socket;
    t_modulo modulo;
} t_cliente;


void terminar_servidor(int server_df, t_log *logger, t_config* config);
void* atender_cliente(void* arg);
t_cliente* buscar_cliente_por_modulo(t_modulo modulo);

#endif //KERNEL_MEMORY_MAIN_H