#ifndef PCB_H
#define PCB_H

#include <string.h>
#include "utils.h"

typedef enum {
    NEW, READY, EXEC, BLOCK, BLOCK_SUSP, BLOCK_READY, EXIT
} t_estado;

static const char* nombre_estado[] = {
    "NEW", "READY", "EXEC", "BLOCK", "BLOCK_SUSP", "BLOCK_READY", "EXIT"
} 

typedef struct t_pcb {
    uint32_t pid;
    t_estado estado;
    char* path;
    uint32_t prioridad;
} t_pcb;

extern uint32_t contador_pid;

t_pcb* crear_pcb(char* path, uint32_t prioridad);
t_pcb* cambiar_estado_pcb(t_pcb* pcb, t_estado nuevo_estado);

#endif