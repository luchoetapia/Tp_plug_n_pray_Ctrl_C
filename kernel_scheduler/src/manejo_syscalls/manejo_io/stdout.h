#ifndef STDOUT_H
#define STDOUT_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "./utils.h"
#include "utils/serializacion.h"
#include "utils/protocolo.h"
#include "conexiones/conexion_ker_mem.h"

extern t_queue* socket_stdout_disp;
extern sem_t sem_socket_stdout_disp;
extern pthread_mutex_t mutex_socket_stdout_disp;
extern t_list* socket_stdout_ocup;
extern pthread_mutex_t mutex_socket_stdout_ocup;

void iniciar_colas_io_stdout();
void agregar_io_stdout(int* socket);
void solicitar_msg_km(uint32_t pid, int size, uint32_t direccion_logica);
void recibir_msg_a_imprimir(char* msg);
void llamar_io_stdout(uint32_t pid, int size, uint32_t direccion_logica);
void finalizar_io_stdout(int socket_io);

#endif