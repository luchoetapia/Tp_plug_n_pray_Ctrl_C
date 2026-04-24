#include <utils.h>

void logear_info(char* msg) {
    t_log* logger = log_create(
        "kernel_scheduler.log",
        "logs_kernel_scheduler",
        true,
        LOG_LEVEL_INFO
    );

    log_info(logger, msg);
    log_destroy(logger);
}

void logear_error(char* msg) {
    t_log* logger = log_create(
        "kernel_scheduler.log",
        "logs_kernel_scheduler",
        true,
        LOG_LEVEL_ERROR
    );

    log_error(logger, msg);
    log_destroy(logger);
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