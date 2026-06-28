#ifndef SERIALIZACION_SWAP_H
#define SERIALIZACION_SWAP_H

#include "utils/serializacion.h"
#include <string.h>
#include <stdlib.h>

// SWAP -> Kernel Memory: informa tamaño de bloque y tamaño total al iniciar.
void enviar_swap_info(int socket, uint32_t block_size, uint32_t tamanio_total);
void recibir_swap_info(int socket, uint32_t* block_size, uint32_t* tamanio_total);

// Kernel Memory -> SWAP: escritura de un bloque (nro de bloque + contenido).
void enviar_swap_write_block(int socket, uint32_t nro_bloque, void* datos, uint32_t tamanio);
void recibir_swap_write_block(int socket, uint32_t* nro_bloque, void** datos, uint32_t* tamanio);

// Kernel Memory -> SWAP: lectura de un bloque (solo el nro de bloque).
void enviar_swap_read_block(int socket, uint32_t nro_bloque);
uint32_t recibir_swap_read_block(int socket);

// SWAP -> Kernel Memory: respuesta de lectura con los bytes del bloque.
void enviar_swap_read_response(int socket, void* datos, uint32_t tamanio);
void* recibir_swap_read_response(int socket, uint32_t* tamanio);

#endif
