#ifndef SWAP_H
#define SWAP_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>
#include <commons/log.h>

#include "utils/socket.h"
#include "utils/protocolo.h"
#include "utils/serializacion.h"

// Estado del archivo de SWAP
extern t_log* logger;
extern FILE* archivo_swap;
extern uint32_t swap_block_size;
extern uint32_t swap_file_size;
extern pthread_mutex_t mutex_swap;

// Crea (o trunca) el archivo de SWAP con el tamaño indicado y guarda los
// parametros de bloque para las operaciones de lectura/escritura.
bool inicializar_archivo_swap(char* path, uint32_t tamanio, uint32_t block_size);

// Escribe 'tamanio' bytes en el bloque indicado.
void escribir_bloque(uint32_t nro_bloque, void* datos, uint32_t tamanio);

// Lee un bloque completo. Devuelve los bytes leidos y setea *tamanio.
void* leer_bloque(uint32_t nro_bloque, uint32_t* tamanio);

// Loop principal: atiende los pedidos de lectura/escritura del Kernel Memory.
void atender_kernel_memory(int socket_kernel);

#endif
