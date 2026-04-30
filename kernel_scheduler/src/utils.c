#include <utils.h>

t_log* logger_scheduler;

void iniciar_logger(void) {
    logger_scheduler = log_create("kernel_scheduler.log", "KERNEL", true, LOG_LEVEL_INFO);
    if (logger_scheduler == NULL) {
        perror("No se pudo crear el logger");
        exit(EXIT_FAILURE);
    }
}

void finalizar_logger(void) {
    log_destroy(logger_scheduler);
}

void logear_info(const char* formato, ...) {
    va_list args;
    va_start(args, formato);
    
    // Usamos log_reporte para pasarle el nivel y los argumentos variables
    char* mensaje = string_from_vformat(formato, args);
    log_info(logger_scheduler, "%s", mensaje);
    
    free(mensaje);
    va_end(args);
}

void logear_error(const char* formato, ...) {
    va_list args;
    va_start(args, formato);
    
    char* mensaje = string_from_vformat(formato, args);
    log_error(logger_scheduler, "%s", mensaje);
    
    free(mensaje);
    va_end(args);
}

char* get_config(char* clave) {
    t_config* config = config_create("./kernel_scheduler.config");
    if(!config) { return NULL; }

    char* resultado = NULL;

    if(config_has_property(config, clave)){
        char* value = config_get_string_value(config, clave);
        resultado = strdup(value) + '\0';
    }

    config_destroy(config);
    return resultado;
}