#ifndef ATENCION_CLIENTE_KERNEL_MEMORY
#define ATENCION_CLIENTE_KERNEL_MEMORY

#include <commons/log.h>
#include <utils/socket.h>
#include <utils/serializacion.h>
#include <utils/protocolo.h>
#include <pthread.h>
#include <globales.h>
#include <commons/collections/list.h>
#include <programas.h>


typedef struct {
    int socket;
    t_modulo modulo;
} t_cliente;

void* atender_cliente(void* arg);
t_cliente* buscar_cliente_por_modulo(t_modulo modulo);
t_cliente *identificar_cliente(int client_df);

#endif //ATENCION_CLIENTE_KERNEL_MEMORY