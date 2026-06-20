#ifndef MEMORIA_FISICA_KERNEL_MEMORY
#define MEMORIA_FISICA_KERNEL_MEMORY

#include <stdint.h>
#include <commons/log.h>
#include <utils/protocolo.h>
#include <pthread.h>
#include <globales.h>
#include <commons/collections/list.h>
#include <memory_sticks.h>

bool leer_memoria_fisica(uint32_t direccion_fisica, void* destino, uint32_t tamanio);
bool escribir_memoria_fisica(uint32_t direccion_fisica, void* origen, uint32_t tamanio);
uint32_t memoria_libre();
uint32_t memoria_total();

#endif //MEMORIA_FISICA_KERNEL_MEMORY