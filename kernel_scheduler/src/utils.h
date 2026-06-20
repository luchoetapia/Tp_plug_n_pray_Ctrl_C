#ifndef UTILS_KERNEL_SCHEDULER
#define UTILS_KERNEL_SCHEDULER

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>

extern t_log* logger_scheduler;
extern t_config* config_scheduler;

void iniciar_logger(void);
void finalizar_logger(void);
void logear_info(const char* formato, ...);
void logear_error(const char* formato, ...);
void iniciar_config(char * path_config);
void finalizar_config(void);
char* get_config(char* clave);

#endif