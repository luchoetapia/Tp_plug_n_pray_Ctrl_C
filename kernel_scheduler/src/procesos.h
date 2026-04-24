#ifndef PROCESOS_H
#define PROCESOS_H

#include <stdio.h>
#include <stdlib.h>
#include "./utils.h"
#include "./protocolo.h"

typedef enum {
    NEW, READY, EXEC, BLOCK, EXIT
} t_estado;

typedef struct {
    uint32_t pid;
    t_estado estado;
    char* path;
    uint32_t prioridad;
    t_registros_cpu registros_cpu;
} t_pcb;

uint32_t contador_pid;

t_queue* cola_new;
t_queue* cola_ready;
t_queue* cola_exec;
t_queue* cola_block;
t_queue* cola_exit;

extern pthread_mutex_t mutex_new;
extern pthread_mutex_t mutex_ready;
extern pthread_mutex_t mutex_exec;
extern pthread_mutex_t mutex_block;
extern pthread_mutex_t mutex_exit;

t_pcb* crear_pcb(char* path);
void inicializar_colas();

#endif