#include "main.h"

int main(int argc, char* argv[]) {
    char* puerto;
    char* log_level_str;
    char* segment_max_size;
    char* allocation_strategy;
    char* instruction_delay;
    char* compaction_delay;
    char* scripts_basepath;

    t_config* config = iniciar_config();

    log_level_str = leer_config_basico(config, "LOG_LEVEL");
    t_log_level log_level = obtener_log_level(log_level_str);
    t_log* logger = iniciar_logger(log_level);
    log_info(logger, "Logger andando");

    leer_config(config, "VALOR_PRUEBA", logger);

    puerto = leer_config(config, "KMEMORY_PORT", logger);
    segment_max_size = leer_config(config, "SEGMENT_MAX_SIZE", logger);
    allocation_strategy = leer_config(config, "ALLOCATION_STRATEGY", logger);
    instruction_delay = leer_config(config, "INSTRUCTION_DELAY", logger);
    compaction_delay = leer_config(config, "COMPACTION_DELAY", logger);
    scripts_basepath = leer_config(config, "SCRIPTS_BASEPATH", logger);
    

    int server_df = iniciar_servidor(puerto);

    log_info(logger, "Kernel Memory se encuentra levantado");
    
    int client_df = esperar_cliente(server_df);


    terminar_servidor(server_df, config, logger);

    return EXIT_SUCCESS;
}

void terminar_servidor(int server_df, t_config* config, t_log* logger) {
    config_destroy(config);
    close(server_df);
    log_destroy(logger);
}

t_log* iniciar_logger(t_log_level log_level) {
    t_log* logger;

    logger = log_create("kernel_memory.log", "KernelMemory", true, log_level);

    if (logger == NULL) {
        fprintf(stderr, "Error al crear el logger\n");
        exit(EXIT_FAILURE);
    }

    return logger;
}

t_config* iniciar_config(void) {
    t_config* nuevo_config;
    nuevo_config = config_create("./kernel_memory.config");

    if(nuevo_config == NULL) {
        printf("No se pudo leer el archivo de configuración\n");
        exit(EXIT_FAILURE);
    }

    return nuevo_config;
}

char* leer_config(t_config* config, char* valor, t_log* logger){
    if(config_has_property(config, valor)) {
        char* aux = config_get_string_value(config, valor);
        log_info(logger, "Leyendo valor %s de .config: %s", valor, aux);
        return aux;
    } else {
        log_error(logger, "No se encontró la propiedad %s en el archivo de configuración.", valor);
        return NULL;
    }
}

char* leer_config_basico(t_config* config, char* clave) {
    if (config_has_property(config, clave)) {
        return config_get_string_value(config, clave);
    } else {
        printf("No se encontró la propiedad %s\n", clave);
        return NULL;
    }
}

t_log_level obtener_log_level(char* level_str) {
    if (strcmp(level_str, "TRACE") == 0) return LOG_LEVEL_TRACE;
    if (strcmp(level_str, "DEBUG") == 0) return LOG_LEVEL_DEBUG;
    if (strcmp(level_str, "INFO") == 0) return LOG_LEVEL_INFO;
    if (strcmp(level_str, "WARNING") == 0) return LOG_LEVEL_WARNING;
    if (strcmp(level_str, "ERROR") == 0) return LOG_LEVEL_ERROR;

    return LOG_LEVEL_INFO; // default
}