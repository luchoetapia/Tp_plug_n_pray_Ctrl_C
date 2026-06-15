#ifndef UTILS_KERNEL_MEMORY
#define UTILS_KERNEL_MEMORY

#include <commons/config.h>
#include <commons/log.h>
#include <stdlib.h>
#include <commons/string.h>
#include <stdio.h>
#include <string.h>
#include <globales.h>

t_log* iniciar_logger(t_log_level log_level);
t_config* iniciar_config(char* argumento);
char* leer_config(t_config* config, char* valor, t_log* logger);
char* leer_config_basico(t_config* config, char* clave);
t_log_level obtener_log_level(char* level_str);
t_cliente* buscar_cliente_por_modulo(t_modulo modulo);
void avisar_cpus_nuevo_memory_stick(char *ip, char *puerto, uint32_t tamanio);
void guardar_memory_stick(char* ip, char* puerto, uint32_t tamanio);
void notificar_kernel_scheduler_mem_disp();

#endif //UTILS_KERNEL_MEMORY
