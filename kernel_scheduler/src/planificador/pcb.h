#ifndef PCB_H
#define PCB_H

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>

#include "utils.h"

typedef enum {
    NEW, READY, EXEC, BLOCK, BLOCK_SUSP, BLOCK_READY, EXIT
} t_estado;

extern const char* nombre_estado[];

typedef struct t_pcb {
    uint32_t pid;
    t_estado estado;
    char* path;
    uint32_t prioridad;
    int rafaga;
} t_pcb;

extern uint32_t contador_pid;
extern t_list* lista_pcb;
extern pthread_mutex_t mutex_lista_pcb;

void iniciar_lista_pcb();
t_pcb* crear_pcb(char* path, uint32_t prioridad);
t_pcb* cambiar_estado_pcb(t_pcb* pcb, t_estado nuevo_estado);
t_pcb* obtener_por_pid(uint32_t pid);
void cambiar_prioridad(uint32_t pid, uint32_t nueva_prioridad);

#endif