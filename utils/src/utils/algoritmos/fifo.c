#include "fifo.h"

// Encola el proceso al final de READY.
void fifo_agregar_proceso(t_queue* cola_ready, t_pcb* pcb) {
    queue_push(cola_ready, pcb);
}

// Retorna el primer proceso de la cola (head), sin bloquearse.
// Retorna NULL si la cola está vacía.
t_pcb* fifo_proximo_proceso(t_queue* cola_ready) {
    if (queue_is_empty(cola_ready))
        return NULL;
    return queue_pop(cola_ready);
}