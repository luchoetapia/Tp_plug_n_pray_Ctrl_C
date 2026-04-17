#include "cliente.h"

int init_cliente(t_log* logger, char* ip, char* puerto) {

    int conexion = crear_conexion(ip, puerto);

    if (conexion == -1) {
        log_error(logger, "Fallo al conectar con el kernel");
        return -1;
    }

    log_info(logger, "Conexion establecida con el kernel scheduler");

    enviar_identificacion_modulo(conexion, MODULO_IO);

    return conexion;
}

t_config_io leer_configuracion(t_log* logger) {
    t_config_io config_io;
    t_config* config = config_create("./io.config");

    if (config == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración");
        exit(EXIT_FAILURE);
    }
    
    char* dirIp= config_get_string_value(config, "IP_KERNELSCH");

    config_io.ip_kernel= malloc(17);
    memccpy(config_io.ip_kernel, dirIp, 0, 16);
    config_io.ip_kernel[16] = '\0';

    char* direcPort= config_get_string_value(config, "PUERTO_KERNELSCH");

    config_io.puerto_kernel= malloc(5);
    memccpy(config_io.puerto_kernel, direcPort, 0, 4);
    config_io.puerto_kernel[4] = '\0';


    return config_io;
}