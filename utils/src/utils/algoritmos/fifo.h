#ifndef FIFO_H
#define FIFO_H

#include <stdlib.h>
#include <stdio.h>
#include <commons/collections/queue.h>
#include "../../kernel_scheduler/src/procesos.h"

void fifo_agregar_proceso(t_queue* cola_ready, t_pcb* pcb);
t_pcb* fifo_proximo_proceso(t_queue* cola_ready);   
#endif