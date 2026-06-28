#ifndef KERNEL_MEMORY_CONEXION_SWAP_H
#define KERNEL_MEMORY_CONEXION_SWAP_H

#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>
#include <swap/serializacion_swap.h>
#include <globales.h>
#include <utils/serializacion.h>
#include <utils/protocolo.h>

typedef struct {
    int socket;
    uint32_t block_size;
    uint32_t tamanio_total;
    bool conectado;
    pthread_mutex_t mutex; // serializa pedidos request/response sobre el socket
} t_conexion_swap;

extern t_conexion_swap conexion_swap;

void inicializar_conexion_swap(void);
void atender_conexion_swap(int socket);
bool hay_swap_conectado(void);
uint32_t cantidad_bloques_swap(void);
bool escribir_bloque_swap(uint32_t nro_bloque, void* datos, uint32_t tamanio);
void* leer_bloque_swap(uint32_t nro_bloque, uint32_t* tamanio);

#endif // KERNEL_MEMORY_CONEXION_SWAP_H
