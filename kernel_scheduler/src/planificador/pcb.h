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

// Input de IO STDIN que debe escribirse en memoria recien cuando el proceso
// este en memoria principal (despues de des-suspender). Ver fin_io_stdin.
typedef struct t_stdin_pendiente {
    int size;
    uint32_t direccion_logica;
    char* msg;
} t_stdin_pendiente;

typedef struct t_pcb {
    uint32_t pid;
    t_estado estado;
    char* path;
    uint32_t prioridad;
    int rafaga;
    t_stdin_pendiente* stdin_pendiente; // NULL salvo que haya un STDIN esperando volver de SWAP
} t_pcb;

extern uint32_t contador_pid;
extern t_list* lista_pcb;
extern pthread_mutex_t mutex_lista_pcb;

void iniciar_lista_pcb();
t_pcb* crear_pcb(char* path, uint32_t prioridad);
t_pcb* cambiar_estado_pcb(t_pcb* pcb, t_estado nuevo_estado);
void destruir_pcb(t_pcb* pcb);
t_pcb* obtener_por_pid(uint32_t pid);
void cambiar_prioridad(uint32_t pid, uint32_t nueva_prioridad);

#endif