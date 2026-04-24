#include "procesos.h"

t_pcb* crear_pcb(char* path) {
    t_pcb* pcb = malloc(sizeof(t_pcb));

    pcb->pid = contador_pid++;
    pcb->estado = NEW;
    pcb->path = strdup(path);
    pcb->prioridad = 0; // Asignar prioridad por defecto, se puede modificar luego

    pcb->registros_cpu.pc = 0; // Inicializar el contador de programa
    pcb->registros_cpu.sp = 0; // Inicializar el puntero de pila
    pcb->registros_cpu.ax = 0; // Inicializar el registro ax
    pcb->registros_cpu.bx = 0; // Inicializar el registro bx
    pcb->registros_cpu.cx = 0; // Inicializar el registro cx
    pcb->registros_cpu.dx = 0; // Inicializar el registro dx

    logear_info("PCB creado con PID %d para el proceso %s", pcb->pid, pcb->path);
    return pcb;
}

void inicializar_colas() {
    cola_new = queue_create();
    cola_ready = queue_create();
    cola_exec = queue_create();
    cola_block = queue_create();
    cola_exit = queue_create();

    logear_info("Colas de procesos inicializadas");
}