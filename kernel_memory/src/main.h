#ifndef KERNEL_MEMORY_MAIN_H
#define KERNEL_MEMORY_MAIN_H

#include <commons/config.h>
#include <commons/log.h>
#include <utils/socket.h>
#include <commons/string.h>
#include <stdio.h>

void terminar_servidor(int server_df, t_config* config, t_log* logger);
t_log* iniciar_logger(t_log_level log_level);
t_config* iniciar_config(void);
char* leer_config(t_config* config, char* valor, t_log* logger);
char* leer_config_basico(t_config* config, char* clave);
t_log_level obtener_log_level(char* level_str);

#endif //KERNEL_MEMORY_MAIN_H