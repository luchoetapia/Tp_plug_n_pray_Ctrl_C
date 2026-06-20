#ifndef MEMORIA_CPU_H_
#define MEMORIA_CPU_H_

#include <stdint.h>
#include <stdbool.h>

#include "conexiones.h"

t_memory_stick_conexion* buscar_memory_stick(uint32_t dir_fisica);
uint32_t obtener_offset_stick(t_memory_stick_conexion* stick, uint32_t dir_fisica);
uint32_t bytes_hasta_fin_stick(t_memory_stick_conexion* stick, uint32_t dir_fisica);

bool cpu_leer_memoria(uint32_t dir_fisica, void* destino, uint32_t tamanio);
bool cpu_escribir_memoria(uint32_t dir_fisica, void* datos, uint32_t tamanio);

#endif