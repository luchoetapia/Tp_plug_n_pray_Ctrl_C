#ifndef CONEXION_KER_MEM
#define CONEXION_KER_MEM

#include <commons/collections/queue.h>
#include <semaphore.h>
#include <pthread.h>
#include <stdlib.h>

#include "utils.h"
#include "utils/serializacion.h"

extern int socket_ker_mem;

// Serializa TODO envio hacia el Kernel Memory: varios hilos (syscalls, timers de
// suspension, fin_io, hilo_ker_mem) escriben al mismo socket. Sin esto los bytes
// de dos paquetes se intercalan y memoria lee frames corruptos (opcodes basura).
extern pthread_mutex_t mutex_envio_ker_mem;
void enviar_a_ker_mem(t_paquete* paquete);

// Creacion proceso
extern pthread_mutex_t mutex_crear_proceso;
extern sem_t sem_proceso_creado;

// Semaforos syscalls memorias
extern sem_t sem_mem_alloc;
extern sem_t sem_mem_free;

void guardar_socket_ker_mem(int socket);
void guardar_respuesta_creacion(int* res);
bool solicitar_creacion_a_ker_mem(uint32_t pid, char* path);
void finalizar_proceso(uint32_t pid);
void escribir_input_io(uint32_t pid, int size, uint32_t direccion_logica, char* msg);
void respuesta_io_stdin();
void pedir_output_io(uint32_t pid, int size, uint32_t direccion_logica);
// Devuelve true si la memoria pudo crear el segmento, false si no habia espacio.
bool solicitar_mem_alloc(uint32_t pid, uint32_t id_segmento, int size);
void solicitar_mem_free(uint32_t pid, uint32_t id_segmento);
void respuesta_mem_alloc(bool exito);
void respuesta_mem_free();

// Mediano plazo
extern pthread_mutex_t mutex_dessuspension;
extern sem_t sem_dessuspension;
void notificar_suspension_a_ker_mem(uint32_t pid);
bool solicitar_dessuspension_a_ker_mem(uint32_t pid);
void guardar_respuesta_dessuspension(bool entro);

void notificar_fin_proceso(uint32_t pid);

#endif