#ifndef PROGRAMAS_KERNEL_MEMORY
#define PROGRAMAS_KERNEL_MEMORY

#include <globales.h>
#include <commons/collections/list.h>
#include <utils/protocolo.h>
#include <commons/log.h>
#include <string.h>

char *obtener_instruccion(uint32_t pid, int pc);
t_programa *buscar_programa(uint32_t pid);
t_programa *cargar_programa(uint32_t pid, char *path);
void guardar_programa(t_programa *programa);
int calcular_tamanio_programa(t_list *instrucciones);
bool hay_memoria_suficiente(int tamanio);
void reservar_memoria(int tamanio);
void destruir_programa(t_programa* programa);
t_contexto_ejecucion* buscar_contexto(uint32_t pid);
void actualizar_contexto(t_contexto_ejecucion* nuevo);
t_contexto_ejecucion *crear_contexto_inicial(uint32_t pid);
void guardar_contexto(t_contexto_ejecucion *contexto);

#endif // PROGRAMAS_KERNEL_MEMORY