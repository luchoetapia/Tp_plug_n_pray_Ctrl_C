#include "cliente.h"

int init_cliente(t_log* logger, char* ip, char* puerto) {

    int conexion = crear_conexion(ip, puerto);

    if (conexion == -1) {
        log_error(logger, "Fallo al conectar con el kernel memory");
        return -1;
    }

    log_info(logger, "Conexion establecida con el kernel memory");

    return conexion;
}

t_config_swap leer_configuracion(t_log* logger) {
    t_config_swap config_swap;
    
    t_config* config = config_create("./swap.config");

    if (config == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración");
        exit(EXIT_FAILURE);
    }

    config_swap.ip_kernelMemory = copiar_string_config(config, "IP_KERNELMEMORY");
    config_swap.puerto_kernelMemory = copiar_string_config(config, "PUERTO_KERNELMEMORY");

    return config_swap;
}

void esperar_mensajes_kernel_memory(int socket_kernel, t_log* logger) {
    while (1) {
        int cod_op = recibir_operacion(socket_kernel);

        if (cod_op == -1) {
            log_error(logger, "Kernel Memory se desconecto");
            break;
        }
    }
}