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

 t_config_io leer_configuracion(t_log* logger, char* path_config) {
    t_config_io config_io;
    t_config* config = config_create(path_config);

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

    config_destroy(config);
    return config_io;
}
tipo_io obtener_tipo_io(char* tipo_io, t_log* logger) {
    if (strcmp(tipo_io, "STDIN") == 0) {
        log_info(logger, "IO tipo STDIN");
        return IO_STDIN;
    }
    else if (strcmp(tipo_io, "STDOUT") == 0) {
        log_info(logger, "IO tipo STDOUT");
        return IO_STDOUT;
    }
    else if (strcmp(tipo_io, "SLEEP") == 0) {
        log_info(logger, "IO tipo SLEEP");
        return IO_SLEEP;
    }
    else {
        log_error(logger, "Tipo de IO desconocido");
        exit(EXIT_FAILURE);
    }
}
void atender_io(int conexion_kernel, t_log* logger, tipo_io tipo) {

    log_info(logger, "Esperando peticiones del Kernel...");

    while (1) {
        int op = recibir_operacion(conexion_kernel);

        if (op <= 0) {
            log_error(logger, "Se desconecto el kernel");
            break;
        }

        log_info(logger, "Operacion recibida: %d", op);

        switch (tipo) {
            case IO_STDIN:
                log_info(logger, "Ejecutando IO STDIN");
                // aca va la logica de stdin
                break;

            case IO_STDOUT:
                log_info(logger, "Ejecutando IO STDOUT");
                // aca va la logica de stdout
                break;

            case IO_SLEEP:
                log_info(logger, "Ejecutando IO SLEEP");
                // aca va la logica de sleep
                break;
        }
    }
}