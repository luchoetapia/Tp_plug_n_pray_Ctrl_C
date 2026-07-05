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
#include <utils.h>
#include <contextos.h>
#include <segmentos.h>
#include <memory_sticks.h>
#include <memoria_usuario.h>
#include <swap/conexion_swap.h>
#include <swap/suspension.h>

void* atender_cliente(void* arg);
void procesar_operacion(int client_df, int op);
t_cliente *identificar_cliente(int client_df);
void eliminar_cliente(int client_df);

#endif //ATENCION_CLIENTE_KERNEL_MEMORY