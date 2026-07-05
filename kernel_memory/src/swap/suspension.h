#ifndef KERNEL_MEMORY_SUSPENSION_H
#define KERNEL_MEMORY_SUSPENSION_H

#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>
#include <commons/collections/list.h>
#include <globales.h>
#include <contextos.h>
#include <segmentos.h>
#include <memoria_fisica.h>
#include <swap/conexion_swap.h>

// Asociacion de un segmento suspendido con los bloques de SWAP que lo contienen.
// Los bloques se asignan por segmento: nunca un bloque mezcla 2 segmentos.
typedef struct {
    uint32_t pid;
    uint32_t id_segmento;
    uint32_t tamanio;
    t_list* bloques; // lista de uint32_t* (numeros de bloque, en orden)
} t_segmento_swap;

extern t_list* segmentos_swap;
extern pthread_mutex_t mutex_segmentos_swap;

void inicializar_admin_swap(void);

// Libera todos los segmentos (en memoria principal y/o en SWAP), el contexto y
// el programa asociados al Proceso.
void finalizar_proceso_memoria(uint32_t pid);

// Mueve todos los segmentos del Proceso desde los Memory Sticks al SWAP,
// liberando la memoria principal a medida que cada segmento se copia.
bool suspender_proceso(uint32_t pid);

// Restaura todos los segmentos del Proceso desde el SWAP a memoria principal,
// regenerando la tabla de segmentos. Solo lo hace si entran sin disparar
// compactacion; en caso contrario devuelve false sin modificar nada.
bool dessuspender_proceso(uint32_t pid);

#endif // KERNEL_MEMORY_SUSPENSION_H
