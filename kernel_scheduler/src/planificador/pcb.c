#include "planificador/pcb.h"

uint32_t contador_pid = 0;
const char* nombre_estado[] = {
    "NEW", "READY", "EXEC", "BLOCK", "SUSP. BLOCK", "SUSP. READY", "EXIT"
};

t_pcb* crear_pcb(char* path, uint32_t prioridad) {
    t_pcb* pcb = malloc(sizeof(t_pcb));

    pcb->pid = contador_pid;
    pcb->estado = NEW;
    pcb->path = strdup(path);
    pcb->prioridad = prioridad;

    logear_info("## (%d) Se crea el proceso - Estado: NEW", contador_pid);

    contador_pid++;
    return pcb;
}

t_pcb* cambiar_estado_pcb(t_pcb* pcb, t_estado nuevo_estado) {
    t_estado estado_viejo = pcb -> estado;
    pcb -> estado = nuevo_estado;

    logear_info("## (%d) Pasa del estado %s al estado %s", pcb -> pid, nombre_estado[estado_viejo], nombre_estado[nuevo_estado]);

    return pcb;
}


