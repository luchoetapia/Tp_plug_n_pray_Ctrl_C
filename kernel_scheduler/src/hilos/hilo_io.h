#ifndef HILO_IO
#define HILO_IO

#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

#include "./utils.h"
#include "./utils/protocolo.h"
#include "utils/serializacion.h"
#include "manejo_syscalls/manejo_io/sleep.h"

void hilo_io(int socket_io);
#endif