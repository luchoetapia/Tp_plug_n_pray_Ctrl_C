#include "planificador/pcb.h"

uint32_t contador_pid = 0;

t_pcb* crear_pcb(char* path, uint32_t prioridad) {
    _pcb* pcb = malloc(sizeof(t_pcb));

    pcb->pid = contador_pid;
    pcb->estado = NEW;
    pcb->path = strdup(path);
    pcb->prioridad = prioridad;

    logear_info("Se creo un nuevo proceso\n - pid: %d\n - path: %s\n - prioridad: %d", contador_pid, path, prioridad);

    contador_pid++;
    return pcb;
}

t_pcb* cambiar_estado_pcb(t_pcb* pcb, t_estado nuevo_estado) {
    pcb -> estado = nuevo_estado;
    logear_info("El proceso %d paso a estado %s", pcb -> pid, nuevo_estado);

    return pcb;
}


