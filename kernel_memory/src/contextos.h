#ifndef CONTEXTOS_KERNEL_MEMORY
#define CONTEXTOS_KERNEL_MEMORY

#include <commons/log.h>
#include <stdlib.h>
#include <commons/string.h>
#include <stdio.h>
#include <string.h>
#include <globales.h>
#include <commons/collections/list.h>

t_contexto_ejecucion* buscar_contexto(uint32_t pid);
void actualizar_contexto(t_contexto_ejecucion* nuevo);
t_contexto_ejecucion *crear_contexto_inicial(uint32_t pid);
void guardar_contexto(t_contexto_ejecucion *contexto);

#endif //CONTEXTOS_KERNEL_MEMORY