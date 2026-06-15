#ifndef UTILS_KERNEL_MEMORY
#define UTILS_KERNEL_MEMORY

#include <commons/config.h>
#include <commons/log.h>
#include <stdlib.h>
#include <commons/string.h>
#include <stdio.h>

t_log* iniciar_logger(t_log_level log_level);
t_config* iniciar_config(char* argumento);
char* leer_config(t_config* config, char* valor, t_log* logger);
char* leer_config_basico(t_config* config, char* clave);
t_log_level obtener_log_level(char* level_str);

#endif //UTILS_KERNEL_MEMORY
