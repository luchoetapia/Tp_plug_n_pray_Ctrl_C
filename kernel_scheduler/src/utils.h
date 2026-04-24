#ifndef UTILS_KERNEL_SCHEDULER
#define UTILS_KERNEL_SCHEDULER

#include <stdlib.h>
#include <stdio.h>
#include <commons/log.h>

extern t_log* logger_scheduler;

void iniciar_logger(void);
void finalizar_logger(void);
void logear_info(char* msg);
void logear_error(char* msg);
char* get_config(char* clave);

#endif