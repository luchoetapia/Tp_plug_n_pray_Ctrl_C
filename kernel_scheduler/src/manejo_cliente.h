#ifndef MANEJO_CLIENTE
#define MANEJO_CLIENTE

#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include "utils/serializacion.h"
#include "utils/protocolo.h"
#include "utils.h"
#include "./conexiones/conexiones.h"
#include "./procesos.h"

// Hilos
#include "./hilos/hilo_io.h"
#include "./hilos/hilo_cpu.h"


void* reconocer_cliente(void* arg);
void validar_modulo(int* conexion);

#endif