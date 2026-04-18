
#include "server.h"
struct_config leer_configuracion(t_log* logger) {
    struct_config st_config; 
    t_config* configuration = config_create("./stick.config");
    
    //LEE EL PUERTO INICIAL
    char* dirIp = config_get_string_value(configuration, "IP_STICK");
    char* dirPort = config_get_string_value(configuration, "STICK_PORT");
    
    st_config.stick_port = malloc(5);
    memccpy(st_config.stick_port, dirPort, 0, 4);
    st_config.stick_port[4] = '\0'; 
    
    st_config.ip_stick = malloc(17);
    memccpy(st_config.ip_stick, dirIp, 0, 16);
    st_config.ip_stick[16] = '\0';
    

    log_info(logger, "Puerto: %s", st_config.stick_port);

    return st_config;
}

int init_server(t_log* logger, char* stick_port){
    int servidor = iniciar_servidor(stick_port);

    if (servidor == -1) {
        return servidor;
    }

    log_info(logger, "El memory stick se levanto correctamente");
    return servidor;

}
int establecer_conexion(t_log* logger,int servidor){
   
    int socket_cliente = esperar_cliente(servidor);
    
    if (socket_cliente < 0) {
        return -1;
    }

    log_info(logger, "Se conecto un cliente");
    return socket_cliente;
}