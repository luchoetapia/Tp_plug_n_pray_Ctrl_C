#ifndef MEMORY_STICKS_KERNEL_MEMORY
#define MEMORY_STICKS_KERNEL_MEMORY

#include <commons/config.h>
#include <commons/log.h>
#include <stdlib.h>
#include <commons/string.h>
#include <stdio.h>
#include <string.h>
#include <globales.h>
#include <commons/collections/list.h>
#include <memoria_usuario.h>
#include <segmentos.h>
#include <utils.h>
#include <utils/serializacion.h>
#include <utils/socket.h>

void avisar_cpus_nuevo_memory_stick(char *ip, char *puerto, uint32_t tamanio);
void avisar_sticks_existentes_a_cpu(int socket_cpu);
void guardar_memory_stick(char* ip, char* puerto, uint32_t tamanio);
void notificar_kernel_scheduler_mem_disp();
void notificar_kernel_scheduler_mem_corrupta();
t_memory_stick* buscar_memory_stick(uint32_t direccion_fisica);
uint32_t obtener_offset_stick(t_memory_stick* stick, uint32_t direccion_fisica);
uint32_t bytes_hasta_fin_stick(t_memory_stick* stick, uint32_t direccion_fisica);
t_memory_stick* buscar_siguiente_stick(t_memory_stick* stick_actual);


#endif //MEMORY_STICKS_KERNEL_MEMORY