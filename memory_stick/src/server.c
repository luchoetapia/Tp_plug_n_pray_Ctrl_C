
#include "server.h"
struct_config leer_configuracion(t_log* logger) {
    struct_config st_config; 
    t_config* configuration = config_create("./stick.config");
    
    //LEE EL PUERTO INICIAL
    char* dirPort = config_get_string_value(configuration, "STICK_PORT");
    
    st_config.stick_port = malloc(5);
    memccpy(st_config.stick_port, dirPort, 0, 4);
    st_config.stick_port[4] = '\0';
    

    log_info(logger, "Puerto: %s", st_config.stick_port);

    return st_config;
}