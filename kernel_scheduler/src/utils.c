#include <utils.h>

t_log* logger_scheduler;
t_config* config_scheduler;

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

void iniciar_config(char * path_config) {
    config_scheduler = config_create(path_config);

    if (config_scheduler == NULL) {
        logear_error("No se pudo crear el config");
        exit(EXIT_FAILURE);
    }
}

void finalizar_config(void) {
    config_destroy(config_scheduler);
}

char* get_config(char* clave) {
    if(!config_scheduler) { return NULL; }

    char* resultado = NULL;

    if(config_has_property(config_scheduler, clave)){
        char* value = config_get_string_value(config_scheduler, clave);
        resultado = strdup(value) + '\0';
    }

    return resultado;
}