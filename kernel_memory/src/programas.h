#ifndef PROGRAMAS_KERNEL_MEMORY
#define PROGRAMAS_KERNEL_MEMORY

#include <globales.h>
#include <commons/collections/list.h>
#include <utils/protocolo.h>
#include <commons/log.h>
#include <string.h>
#include <contextos.h>

char *obtener_instruccion(uint32_t pid, int pc);
t_programa *buscar_programa(uint32_t pid);
t_programa *cargar_programa(uint32_t pid, char *path);
void guardar_programa(t_programa *programa);
int calcular_tamanio_programa(t_list *instrucciones);
void destruir_programa(t_programa* programa);

#endif // PROGRAMAS_KERNEL_MEMORY