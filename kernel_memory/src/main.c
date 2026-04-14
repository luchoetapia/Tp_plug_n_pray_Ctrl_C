#include "main.h"

int main(int argc, char* argv[]) {
    saludar("Kernel Memory");
    logger = iniciar_logger();
    log_info(logger, "Logger andando");
    char* puerto;


    t_config* nuevo_config;
    nuevo_config = config_create("./KernelMemory.config");
    if(nuevo_config == NULL) {
        return EXIT_FAILURE;
    }

    if(config_has_property(nuevo_config, "VALOR_PRUEBA")) {
        char* valor = config_get_string_value(nuevo_config, "VALOR_PRUEBA");
        log_info(logger, "El valor es: %s", valor);
    } else {
        log_error(logger, "No se encontró la propiedad VALOR_PRUEBA en el archivo de configuración.");
    }

    if(config_has_property(nuevo_config, "KMEMORY_PORT")) {
        puerto = config_get_string_value(nuevo_config, "KMEMORY_PORT");
        log_info(logger, "El puerto es: %s", puerto);
    } else {
        log_error(logger, "No se encontró la propiedad KMEMORY_PORT en el archivo de configuración.");
    }


    int server_df = iniciar_servidor(puerto);
    int client_df = esperar_cliente(server_df);


    terminar_servidor(server_df, nuevo_config, logger); //tendria que terminar el cliente tambien 

    return EXIT_SUCCESS;
}

void terminar_servidor(int server_df, t_config* config, t_log* logger) {
    config_destroy(config);
    close(server_df);
    log_destroy(logger);
}

t_log* iniciar_logger(void) {
    t_log* logger;

    logger = log_create("kernel_memory.log", "KernelMemory", true, LOG_LEVEL_INFO);

    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }

    return logger;
}