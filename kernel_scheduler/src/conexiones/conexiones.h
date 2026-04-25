#ifndef CONEXION_H
#define CONEXION_H

#include <stdio.h>
#include <stdlib.h>
#include <commons/collections/queue.h>
#include <pthread.h>
#include "utils.h"

extern int socket_ker_mem;
extern t_queue* cpus_disponibles;
extern t_queue* cpus_ocupados;
extern t_queue* ios_disponibles;
extern t_queue* ios_ocupados;

extern pthread_mutex_t mutex_cpus_disponibles;
extern pthread_mutex_t mutex_cpus_ocupados;
extern pthread_mutex_t mutex_ios_disponibles;
extern pthread_mutex_t mutex_ios_ocupados;

extern sem_t sem_cpus_disponibles;
extern sem_t sem_cpus_ocupados;
extern sem_t sem_ios_disponibles;
extern sem_t sem_ios_ocupados;

void inicializar_colas_conexiones();
void agregar_cpu_nuevo(int conexion_cpu);

#endif