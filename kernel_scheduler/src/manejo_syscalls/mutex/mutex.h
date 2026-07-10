#ifndef MUTEX_H
#define MUTEX_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <commons/collections/queue.h>
#include <pthread.h>

#include "utils.h"
#include "planificador/planificador.h"
#include "utils/protocolo.h"
#include "planificador/pcb.h"

typedef struct mutex_t {
    char* nombre;
    uint8_t valor;
    uint32_t pid_actual;
    t_queue* cola_espera;
    pthread_mutex_t sem_mutex;
    uint32_t prioridad_original;
} mutex_t;

extern t_list* lista_mutex;
extern pthread_mutex_t sem_lista_mutex;

void inicializar_lista_mutex();

void crear_mutex(char* nombre);
void bloquear_mutex(uint32_t pid, int socket_cpu, char* nombre);
void liberar_mutex(uint32_t pid, char* nombre);

void agregar_a_espera(uint32_t pid, mutex_t mutex);
bool siguiente(mutex_t* mutex, uint32_t* pid_out);
void paso_mutex(int socket_cpu);

void herencia_prioridades(mutex_t* mutex, t_pcb* pcb_bloqueada);
#endif