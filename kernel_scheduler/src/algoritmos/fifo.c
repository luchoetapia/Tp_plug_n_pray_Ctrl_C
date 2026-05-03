#include "fifo.h"

// Encola el proceso al final de READY.
void fifo_agregar_proceso(t_queue* cola, t_pcb* pcb) {
    queue_push(cola, pcb);
}

// Retorna el primer proceso de la cola (head), sin bloquearse.
// Retorna NULL si la cola está vacía.
t_pcb* fifo_proximo_proceso(t_queue* cola) {
    if (queue_is_empty(cola))
        return NULL;
    return queue_pop(cola);
}