#ifndef UTILS_KERNEL_MEMORY
#define UTILS_KERNEL_MEMORY

#include <commons/config.h>
#include <commons/log.h>
#include <stdlib.h>
#include <commons/string.h>
#include <stdio.h>
#include <string.h>
#include <globales.h>
#include <utils/serializacion.h>

t_log* iniciar_logger(t_log_level log_level);
t_config* iniciar_config(char* argumento);
char* leer_config(t_config* config, char* valor, t_log* logger);
char* leer_config_basico(t_config* config, char* clave);
t_log_level obtener_log_level(char* level_str);
t_cliente* buscar_cliente_por_modulo(t_modulo modulo);
void recibir_stdin(int socket, uint32_t* pid, int* size, uint32_t* direccion_logica, char** msg);
void recibir_stdout(int socket, uint32_t* pid, int* size, uint32_t* direccion_logica);
void recibir_mem_alloc(int socket, uint32_t* pid, uint32_t* id_segmento, int* size);
void recibir_mem_free(int socket, uint32_t* pid, uint32_t* id_segmento);

#endif //UTILS_KERNEL_MEMORY
