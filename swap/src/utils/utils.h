#ifndef UTILS_SWAP_H
#define UTILS_SWAP_H

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>

extern t_log* logger_swap;
extern t_config* config_swap;

// Configuracion: se debe iniciar antes que el logger, ya que el nivel de log
// se lee desde el archivo de configuracion.
void iniciar_config(char* path_config);
void finalizar_config(void);
char* get_config(char* clave);
int get_config_int(char* clave);

// Logger: toma el nivel de log de la configuracion (LOG_LEVEL).
void iniciar_logger(void);
void finalizar_logger(void);
void logear_info(const char* formato, ...);
void logear_error(const char* formato, ...);

#endif
