#ifndef KER_MEM_H
#define KER_MEM_H

#include <stdio.h>
#include <stdlib.h>
#include <serializeintrin.h>
#include "utils.h"
#include "procesos.h"

void* hilo_ker_mem(void* arg);
void guardar_nuevo_en_new(char* path);

#endif