#ifndef HILO_IO
#define HILO_IO
#include <stdlib.h>
#include <stdio.h>

#include "./utils.h"
#include "./utils/protocolo.h"
#include "./conexiones/conexiones.h"
#include "./procesos.h"
#include "./manejo_io.h"

void* hilo_io(void* arg);
#endif