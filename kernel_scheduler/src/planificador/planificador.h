#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H

#include <commons/collections/queue.h>
#include <commons/collections/list.h>
#include <semaphore.h>
#include <pthread.h>
#include <string.h>

#include "planificador/pcb.h"
#include "conexiones/conexion_ker_mem.h"
#include "conexiones/conexiones_cpu.h"
#include "utils.h"

// Colas y semaforos
// Largo plazo
extern t_queue* cola_new;
extern sem_t sem_new;
extern pthread_mutex_t mutex_new;

// Corto plazo
extern t_queue* cola_ready;
extern t_queue* cola_exec;
extern t_queue* cola_block;
extern sem_t sem_ready;
extern sem_t sem_exec;
extern sem_t sem_block;
extern pthread_mutex_t mutex_ready;
extern pthread_mutex_t mutex_exec;
extern pthread_mutex_t mutex_block;

// Mediano plazo
extern t_queue* cola_block_susp;
extern t_queue* cola_block_ready;
extern sem_t sem_block_susp;
extern sem_t sem_block_ready;
extern pthread_mutex_t mutex_block_susp;
extern pthread_mutex_t mutex_block_ready;

// Corto plazo - Colas Multinivel (CMN)
extern t_list* colas_multinivel;     // lista de t_queue*, el indice es el nivel de prioridad
extern t_list* algoritmos_colas;     // lista de char*, algoritmo (FIFO/RR) de cada cola
extern pthread_mutex_t mutex_multinivel;

void iniciar_colas_planificador();

// Colas Multinivel
bool es_algoritmo_cmn();
void agregar_a_ready(t_pcb* pcb);

// Largo plazo
uint32_t nuevo_proceso(char* path, uint32_t prioridad);
void new_a_ready();
void exec_a_exit(uint32_t pid);

// Corto plazo (Grado de multiprogramacion)
int obtener_quantum();
void ready_a_exec();
void exec_a_block(uint32_t pid);
void block_a_ready(uint32_t pid);
void exec_a_ready(uint32_t pid);

#endif
