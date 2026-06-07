#ifndef PROCESOS_H
#define PROCESOS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <commons/collections/queue.h>
#include <pthread.h>
#include "utils.h"
#include "./utils/protocolo.h"
#include <semaphore.h>
#include "./utils/serializacion.h"
#include "./algoritmos/fifo.h"
#include "./conexiones/conexiones.h"

typedef enum {
    NEW, READY, EXEC, BLOCK, EXIT
} t_estado;

typedef struct t_pcb {
    uint32_t pid;
    t_estado estado;
    char* path;
    uint32_t prioridad;
    t_registros_cpu registros_cpu;
} t_pcb;

extern uint32_t contador_pid;

extern t_queue* cola_new;
extern t_queue* cola_ready;
extern t_queue* cola_exec;
extern t_queue* cola_block;
extern t_queue* cola_exit;

extern pthread_mutex_t mutex_new;
extern pthread_mutex_t mutex_ready;
extern pthread_mutex_t mutex_exec;
extern pthread_mutex_t mutex_block;
extern pthread_mutex_t mutex_exit;

extern sem_t sem_procesos_en_new;
extern sem_t sem_procesos_en_ready;
extern sem_t sem_procesos_en_exec;
extern sem_t sem_procesos_en_block;

extern t_queue* cola_respuestas_memoria;
extern pthread_mutex_t mutex_resp_memoria;
extern sem_t sem_resp_memoria;

t_pcb* crear_pcb(char* path, uint32_t prioridad);
void inicializar_colas();
void* new_to_ready(void* arg);
void pasar_a_ready(t_pcb* pcb);
void pasar_a_exec();
int obtener_quantum();
void pasar_de_exec_a_bloq(uint32_t pid);
t_pcb* borrar_pcb_en_block(uint32_t pid);

#endif