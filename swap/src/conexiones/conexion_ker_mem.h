#ifndef CONEXION_KER_MEM_SWAP
#define CONEXION_KER_MEM_SWAP

#include "utils/socket.h"
#include "utils/protocolo.h"
#include "utils/serializacion.h"
#include "utils/serializacion_swap.h"
#include "utils/utils.h"
#include "swap.h"

// Conecta con el Kernel Memory, se identifica como MODULO_SWAP e informa el
// tamaño de bloque y total del SWAP. Devuelve el socket o -1 ante un error.
int conectar_a_kernel_memory(char* ip, char* puerto);

// Loop principal: atiende los pedidos de lectura/escritura del Kernel Memory.
void atender_kernel_memory(int socket_kernel);

#endif
