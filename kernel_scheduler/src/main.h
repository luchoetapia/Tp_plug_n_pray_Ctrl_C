#ifndef MAIN_KERNEL_SCHEDULER
#define MAIN_KERNEL_SCHEDULER

#include <stdlib.h>
#include <stdio.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <readline/readline.h>

#include <../../utils/src/utils/utils_serv.h>

char* get_config(char* clave);
void logear_info(char* msg);
void logear_error(char* msg);

#endif