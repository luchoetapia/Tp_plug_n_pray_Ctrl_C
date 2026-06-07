// #ifndef MANEJO_IO_H
// #define MANEJO_IO_H

// #include <stdlib.h>
// #include <stdio.h>
// #include <string.h>
// #include <pthread.h>
// #include <commons/collections/queue.h>
// #include <semaphore.h>

// #include "utils.h"
// #include "./utils/serializacion.h"
// #include "./conexiones/conexiones.h"
// #include "./utils/protocolo.h"
// #include "./procesos.h"

// typedef struct io_obj_t {
//     char* type;
//     uint32_t pid;
//     int sleep_time;
//     char* msg;
//     uint32_t direccion;
//     int total_size;
// } io_obj_t;

// void agregar_io_sleep(uint32_t pid, int sleep_time);
// void agregar_io_stdin(uint32_t pid, uint32_t direccion, uint32_t total_size);
// void agregar_io_stdout(uint32_t pid, uint32_t direccion, uint32_t total_size);
// void agregar_a_cola(io_obj_t* obj);
// void enviar_a_io();
// void recibir_mensaje_out(char* msg);
// void procesar_fin_io(uint32_t pid);

// #endif