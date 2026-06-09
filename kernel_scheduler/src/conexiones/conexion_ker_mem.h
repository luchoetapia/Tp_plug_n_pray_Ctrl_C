#ifndef CONEXION_KER_MEM
#define CONEXION_KER_MEM

#include <commons/collections/queue.h>
#include <semaphore.h>
#include <pthread.h>
#include <stdlib.h>

#include "utils.h"
#include "utils/serializacion.h"

extern int socket_ker_mem;

// Creacion proceso
extern pthread_mutex_t mutex_crear_proceso;
extern sem_t sem_proceso_creado;

void guardar_socket_ker_mem(int socket);
void guardar_respuesta_creacion(int* res);
bool solicitar_creacion_a_ker_mem(uint32_t pid, char* path);
void finalizar_proceso(uint32_t pid);
void enviar_input_io(int size, uint32_t direccion_logica, char* msg);
void pedir_output_io(int size, uint32_t direccion_logica);

#endif