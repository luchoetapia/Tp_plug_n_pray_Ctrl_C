#ifndef UTILS_KERNEL_SCHEDULER
#define UTILS_KERNEL_SCHEDULER

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>

extern t_log* logger_scheduler;

void iniciar_logger(void);
void finalizar_logger(void);
void logear_info(const char* formato, ...);
void logear_error(const char* formato, ...);
char* get_config(char* clave);

#endif