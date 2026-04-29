#ifndef HILO_IO
#define HILO_IO
#include <stdlib.h>
#include <stdio.h>

#include "./utils.h"

int hilo_io();
/*
void solicitar_io_sleep(int socket_io, int tiempo_ms);
void solicitar_io_stdout(int socket_io, char* mensaje);
void solicitar_io_stdin(int socket_io, int bytes);
*/
void* hilo_io(void* arg);
#endif