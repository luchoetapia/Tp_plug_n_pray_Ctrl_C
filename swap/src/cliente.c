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

    config_swap.log_level = copiar_string_config(config, "LOG_LEVEL");
    config_swap.swap_file_path = copiar_string_config(config, "SWAP_FILE_PATH");
    config_swap.swap_file_size = (uint32_t) config_get_int_value(config, "SWAP_FILE_SIZE");
    config_swap.block_size = (uint32_t) config_get_int_value(config, "BLOCK_SIZE");
    config_swap.ip_kernelMemory = copiar_string_config(config, "IP_KERNELMEMORY");
    config_swap.puerto_kernelMemory = copiar_string_config(config, "PUERTO_KERNELMEMORY");

    config_destroy(config);

    return config_swap;
}