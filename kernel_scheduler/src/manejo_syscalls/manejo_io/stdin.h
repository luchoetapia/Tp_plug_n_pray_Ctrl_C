#ifndef STDIN_H
#define STDIN_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "./utils.h"
#include "utils/serializacion.h"
#include "utils/protocolo.h"
#include "conexiones/conexion_ker_mem.h"
#include "planificador/planificador.h"

extern t_queue* socket_stin_disp;
extern sem_t sem_socket_stdin_disp;
extern pthread_mutex_t mutex_socket_stdin_disp;
extern t_list* socket_stdin_ocup;
extern pthread_mutex_t mutex_socket_stdin_ocup;

typedef struct t_io_ocupada {
    int* socket;
    int size;
    uint32_t direccion_logica;
} t_io_ocupada;

void iniciar_colas_io_stdin();
void agregar_io_stdin(int* socket);
void llamar_io_stdin(uint32_t pid, int size, uint32_t direccion_logica);
void finalizar_io_stdin(uint32_t pid, int socket_io, char* msg);

#endif