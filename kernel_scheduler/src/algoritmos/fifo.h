#ifndef FIFO_H
#define FIFO_H

#include <stdlib.h>
#include <stdio.h>
#include <commons/collections/queue.h>

typedef struct t_pcb t_pcb;

void fifo_agregar_proceso(t_queue* cola, t_pcb* pcb);
t_pcb* fifo_proximo_proceso(t_queue* cola);   
#endif