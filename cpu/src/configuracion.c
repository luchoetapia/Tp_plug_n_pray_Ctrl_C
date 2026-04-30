#include "configuracion.h"


t_config* config_inicial;
t_log* logger;




t_config* iniciar_config(void)
{
	t_config* nuevo_config = config_create("cpu.config");
    if (nuevo_config == NULL) {
        exit(EXIT_FAILURE);
    }
    return nuevo_config;
}


t_log* iniciar_logger(void)
{

	char* level_str = config_get_string_value(config_inicial, "LOG_LEVEL");
    

    t_log* nuevo_logger = log_create("cpu.log", "cpu", true, log_level_from_string(level_str));
    
    return nuevo_logger;

}

