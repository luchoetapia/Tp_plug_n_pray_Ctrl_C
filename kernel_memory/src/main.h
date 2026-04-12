#ifndef KERNEL_MEMORY_MAIN_H
#define KERNEL_MEMORY_MAIN_H

#include <commons/config.h>
#include <commons/log.h>
#include <utils/hello.h>
#include <utils/utils_serv.h>
#include <commons/string.h>
#include <stdio.h>

void terminar_servidor(int, t_config*, t_log*);
t_log* iniciar_logger(void);

#endif //KERNEL_MEMORY_MAIN_H