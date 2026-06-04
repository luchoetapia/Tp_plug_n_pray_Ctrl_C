#ifndef SLEEP_H
#define SLEEP_H

#include <commons/collections/queue.h>
#include <semaphore.h>
#include <pthread.h>
#include <utils/serializacion.h>
#include <utils/protocolo.h>

#include "utils.h"

extern t_queue* socket_disp;
extern sem_t sem_socket_disp;
extern pthread_mutex_t mutex_socket_disp;
extern t_queue* socket_ocup;
extern pthread_mutex_t mutex_socket_ocup;

void iniciar_colas_io_sleep();
void agregar_io_sleep(int* socket);
void llamar_io_sleep(uint32_t pid, int time);
void finalizar_io_sleep(int* socket);

#endif