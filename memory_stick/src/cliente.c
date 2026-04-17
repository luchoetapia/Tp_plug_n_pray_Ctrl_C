#include "cliente.h"

int init_cliente(t_log* logger, char* ip, char* puerto) {
    
    int conexion = crear_conexion(ip, puerto);

    if (conexion == -1) {
        log_error(logger, "Fallo al conectar con el kernel");
        return -1;
    }

    log_info(logger, "Conexion establecida con el kernel memory");

    return conexion;
}

t_config_io leer_configuracion_cliente(t_log* logger) {

    t_config_io config_io;
    t_config* config = config_create("./stick.config");

    if (config == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración");
        exit(EXIT_FAILURE);
    }
    
    char* dirIp= config_get_string_value(config, "IP_KERNELMEMORY");

    config_io.ip_kernelMemory= malloc(17);
    memccpy(config_io.ip_kernelMemory, dirIp, 0, 16);
    config_io.ip_kernelMemory[16] = '\0';

    char* direcPort= config_get_string_value(config, "PUERTO_KERNELMEMORY");

    config_io.puerto_kernelMemory= malloc(5);
    memccpy(config_io.puerto_kernelMemory, direcPort, 0, 4);
    config_io.puerto_kernelMemory[4] = '\0';


    return config_io;
}