#include <main.h>

int main(int argc, char* argv[]) {
    char* port;
    char* log_level;
    char* planification_algoritmh;
    char* queues_algoritmh;
    char* rr_quantum;
    char* queue_preemption;
    char* suspension_timeout;

    port = get_config("KERNEL_SCHEDULER_PORT");
    log_level = get_config("LOG_LEVEL");
    planification_algoritmh = get_config("PLANIFICATION_ALGORITHM");
    queues_algoritmh = get_config("QUEUES_ALGORITHMS");
    rr_quantum = get_config("RR_QUANTUM");
    queue_preemption = get_config("QUEUE_PREEMPTION");
    suspension_timeout = get_config("SUSPENSION_TIMEOUT");

    int servidor = iniciar_servidor(port);

    if (servidor < 0) {
        return 0;
    }

    logear_info("El kernel scheduler se levanto correctamente");

    int socket_cliente = esperar_cliente(servidor);

    if (socket_cliente < 0) {
        return 0;
    }

    logear_info("Se conecto un cliente");
    return 0;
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

void logear_info(char* msg) {
    t_log* logger = log_create(
        "kernel_scheduler.log",
        "logs_kernel_scheduler",
        true,
        LOG_LEVEL_INFO
    );
    printf("%s\n", msg);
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
