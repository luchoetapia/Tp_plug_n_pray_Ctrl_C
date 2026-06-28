#ifndef KERNEL_MEMORY_SERIALIZACION_SWAP_H
#define KERNEL_MEMORY_SERIALIZACION_SWAP_H

#include <utils/serializacion.h>
#include <string.h>
#include <stdlib.h>

void recibir_swap_info(int socket, uint32_t* block_size, uint32_t* tamanio_total);
void enviar_swap_write_block(int socket, uint32_t nro_bloque, void* datos, uint32_t tamanio);
void enviar_swap_read_block(int socket, uint32_t nro_bloque);
void* recibir_swap_read_response(int socket, uint32_t* tamanio);

#endif // KERNEL_MEMORY_SERIALIZACION_SWAP_H
