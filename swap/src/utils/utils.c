#include "utils/utils.h"

t_log* logger_swap;
t_config* config_swap;

void iniciar_config(char* path_config) {
    config_swap = config_create(path_config);

    if (config_swap == NULL) {
        // Todavia no hay logger, asi que reportamos por stderr.
        fprintf(stderr, "No se pudo crear el config en %s\n", path_config);
        exit(EXIT_FAILURE);
    }
}

void finalizar_config(void) {
    config_destroy(config_swap);
}

char* get_config(char* clave) {
    if (!config_swap) return NULL;

    if (config_has_property(config_swap, clave)) {
        return config_get_string_value(config_swap, clave);
    }

    return NULL;
}

int get_config_int(char* clave) {
    if (!config_swap) return 0;

    return config_get_int_value(config_swap, clave);
}

void iniciar_logger(void) {
    char* log_level = get_config("LOG_LEVEL");
    t_log_level nivel = (log_level == NULL) ? LOG_LEVEL_INFO : log_level_from_string(log_level);

    logger_swap = log_create("swap.log", "SWAP", true, nivel);
    if (logger_swap == NULL) {
        fprintf(stderr, "No se pudo crear el logger\n");
        exit(EXIT_FAILURE);
    }
}

void finalizar_logger(void) {
    log_destroy(logger_swap);
}

void logear_info(const char* formato, ...) {
    va_list args;
    va_start(args, formato);

    char* mensaje = string_from_vformat(formato, args);
    log_info(logger_swap, "%s", mensaje);

    free(mensaje);
    va_end(args);
}

void logear_error(const char* formato, ...) {
    va_list args;
    va_start(args, formato);

    char* mensaje = string_from_vformat(formato, args);
    log_error(logger_swap, "%s", mensaje);

    free(mensaje);
    va_end(args);
}
