#ifndef MEMORIA_USUARIO_KERNEL_MEMORY
#define MEMORIA_USUARIO_KERNEL_MEMORY

#include <commons/log.h>
#include <utils/protocolo.h>
#include <pthread.h>
#include <globales.h>
#include <commons/collections/list.h>
#include <utils.h>
#include <segmentos.h>
#include <memoria_fisica.h>

bool hay_memoria_suficiente(uint32_t tamanio);
bool asignar_segmento(uint32_t pid, uint32_t id_segmento, uint32_t tamanio);
bool escribir_memoria(uint32_t pid, uint32_t direccion_logica, void* datos, uint32_t tamanio);
bool leer_memoria(uint32_t pid, uint32_t direccion_logica, void* destino, uint32_t tamanio);

#endif //MEMORIA_USUARIO_KERNEL_MEMORY