#ifndef UTILS_CONFIG_H_
#define UTILS_CONFIG_H_

#include<stdio.h>
#include<stdlib.h>
#include<signal.h>
#include<unistd.h>
#include<netdb.h>
#include<string.h>
#include<commons/log.h>
#include<commons/config.h>

#include <commons/config.h>

char* copiar_string_config(t_config* config, char* key);

#endif
