#ifndef CONFIGURACION_H_
#define CONFIGURACION_H_

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>

extern t_config* config_inicial;
extern t_log* logger;

t_log* iniciar_logger(void);
t_config* iniciar_config(void);

#endif