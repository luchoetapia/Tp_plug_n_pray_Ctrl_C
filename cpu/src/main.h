#ifndef CLIENT_H_
#define CLIENT_H_

#include<stdio.h>
#include<stdlib.h>
#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>
#include<utils/protocolo.h>
#include<utils/serializacion.h>

#include "../../utils/src/utils/socket.h"


t_log* iniciar_logger(void);
t_config* iniciar_config(void);

#endif 
